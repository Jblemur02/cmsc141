#include "ab/Fx.h"
#include "ab/ArmSheet.h"

namespace ab
{
namespace
{
constexpr Tint kSpark{9.f, 5.2f, 1.9f, 1.f}, kEcho{0.5f, 4.6f, 5.4f, 1.f}, kGold{6.5f, 3.6f, 0.9f, 1.f}, kDanger{9.f, 0.9f, 0.35f, 1.f}, kViolet{3.4f, 1.6f, 6.2f, 1.f};
constexpr Tint kDust{0.42f, 0.36f, 0.30f, 0.34f}, kHeal{1.2f, 4.4f, 2.2f, 1.f}, kIce{2.2f, 4.2f, 5.6f, 1.f};
Tint Fade(const Tint& t, float a) { return {t.r, t.g, t.b, t.a * a}; }
float Hash(uint32_t n) { n = (n ^ 61u) ^ (n >> 16); n *= 9u; n ^= n >> 4; n *= 0x27d4eb2du; n ^= n >> 15; return static_cast<float>(n & 0xffffffu) / 16777216.f; }
/** The colour a trophy leaves in the air. */
Tint BladeTint(Weapon w)
{
	switch (w)
	{
	case Weapon::Refrain: return {2.2f, 3.0f, 3.2f, 1.f};
	case Weapon::SluiceFork: return {0.8f, 2.6f, 3.4f, 1.f};
	case Weapon::ReedWhip: return {2.4f, 3.0f, 1.0f, 1.f};
	case Weapon::LedgerBow: return {3.6f, 2.9f, 1.5f, 1.f};
	case Weapon::HerdCrook: return {4.8f, 2.3f, 1.0f, 1.f};
	case Weapon::BasaltRam: return {3.0f, 2.2f, 1.5f, 1.f};
	case Weapon::HollowPicks: return {2.6f, 2.0f, 3.2f, 1.f};
	case Weapon::TollGlaive: return {4.2f, 2.6f, 1.0f, 1.f};
	case Weapon::SpindleKnives: return {3.2f, 2.4f, 3.6f, 1.f};
	case Weapon::BriarSpear: return {1.6f, 3.4f, 1.5f, 1.f};
	case Weapon::DustFans: return kViolet;
	case Weapon::RegentSwords: return {2.4f, 2.9f, 4.4f, 1.f};
	case Weapon::AnchorAxe: return {0.9f, 2.5f, 3.4f, 1.f};
	case Weapon::CinderMaul: return {6.5f, 2.2f, 0.6f, 1.f};
	case Weapon::ShardRapier: return {3.2f, 3.8f, 4.2f, 1.f};
	case Weapon::FrostShield: return kIce;
	case Weapon::HushBow: return {3.4f, 3.2f, 2.6f, 1.f};
	case Weapon::MasonStaff: return {3.2f, 2.8f, 2.0f, 1.f};
	case Weapon::PruningHook: return {2.4f, 3.6f, 1.2f, 1.f};
	case Weapon::SealBlade: return {6.2f, 1.7f, 0.9f, 1.f};
	case Weapon::SunLance: return {6.4f, 5.2f, 2.8f, 1.f};
	case Weapon::CoralBuckler: return {4.6f, 2.0f, 1.9f, 1.f};
	case Weapon::QuillSaber: return {1.3f, 2.2f, 4.8f, 1.f};
	case Weapon::BalanceScales: return {5.0f, 3.9f, 1.3f, 1.f};
	default: { const Hue& h = SheetOf(w).accent.trail; return {h.r, h.g, h.b, 1.f}; }
	}
}
} // namespace

void Effects::Clear() { motes.clear(); loops.clear(); trails.clear(); bolts.clear(); threads.clear(); sheet = glare = hot = 0.f; }
float Effects::Flash(Vec3& at, bool* powder) const
{
	float best = 0.f;
	if (powder) { *powder = false; }
	for (const Bolt& b : bolts) { if (b.rough > 100.f) { continue; } const float k = (1.f - b.age / b.life) * Clamp01(b.wide / 7.f); if (k > best) { best = k; at = Mix(b.a, b.b, 0.8f); } }
	if (glare * 0.8f > best) { best = glare * 0.8f; at = glareAt; if (powder) { *powder = true; } }
	return softFlash ? best * 0.25f : best;
}
void Effects::Sparks(const Vec3& at, const Vec3& dir, int n, const Tint& c, float speed, float size)
{
	for (int i = 0; i < n && motes.size() < 1100; ++i)
	{
		Mote m;
		m.p = at + Ball() * 6.f; m.v = Norm(dir * 0.9f + Ball()) * (speed * Rand(0.35f, 1.f));
		m.life = Rand(0.14f, 0.36f); m.size = size * Rand(0.18f, 0.42f); m.fall = 900.f; m.drag = 2.4f; m.stretch = Rand(0.018f, 0.04f); m.c = c; m.sheet = Sheet::Streak;
		motes.push_back(m);
	}
}
void Effects::Puff(const Vec3& at, int n, float size, const Tint& c, float speed)
{
	for (int i = 0; i < n && motes.size() < 1100; ++i)
	{
		Mote m;
		const Vec3 b = Ball();
		m.p = at + b * (size * 0.25f); m.v = Vec3(b.x, b.y, std::fabs(b.z) * 0.6f) * (speed * Rand(0.4f, 1.f));
		m.life = Rand(0.35f, 0.8f); m.size = size * Rand(0.6f, 1.1f); m.grow = size * 1.6f; m.drag = 3.f; m.c = c; m.sheet = Sheet::Smoke;
		motes.push_back(m);
	}
}
/** Powder smoke. It leaves with the shot, stops within a pace, and then goes where the air goes. */
void Effects::Smoke(const Vec3& at, const Vec3& dir, int n, float size)
{
	for (int i = 0; i < n && motes.size() < 1100; ++i)
	{
		Mote m;
		const float k = Rand();
		m.p = at + dir * (Rand(0.f, 30.f) * size) + Ball() * (6.f * size); m.v = dir * (Rand(40.f, 620.f) * size) + Ball() * (70.f * size);
		m.life = Rand(1.8f, 4.2f); m.size = size * Rand(9.f, 20.f); m.grow = size * Rand(16.f, 34.f); m.drag = 4.2f; m.fall = -9.f; m.drift = Rand(0.5f, 1.f);
		m.c = {0.52f + 0.16f * k, 0.51f + 0.16f * k, 0.49f + 0.16f * k, 0.30f}; m.sheet = Sheet::Smoke;
		motes.push_back(m);
	}
}
void Effects::Rise(const Vec3& at, int n, float radius, const Tint& c)
{
	for (int i = 0; i < n && motes.size() < 1100; ++i)
	{
		Mote m;
		const float a = Rand(0.f, 360.f);
		m.p = at + YawDir(a) * (radius * std::sqrt(Rand())) + Vec3(0.f, 0.f, Rand(0.f, 60.f)); m.v = Vec3(0.f, 0.f, Rand(60.f, 190.f)) + YawRight(a) * 40.f;
		m.life = Rand(0.5f, 1.1f); m.size = Rand(2.5f, 6.f); m.drag = 0.6f; m.c = c;
		motes.push_back(m);
	}
}
/** Fire, cold or wind thrown forward from the hand. */
void Effects::Fan(const Vec3& at, float yaw, float half, float reach, Element e)
{
	const int n = e == Element::Fire ? 110 : 80;
	for (int i = 0; i < n && motes.size() < 1100; ++i)
	{
		Mote m;
		const float a = yaw + Rand(-half, half), k = Rand(0.35f, 1.f);
		const Vec3 d = YawDir(a);
		m.life = Rand(0.28f, 0.6f); m.drag = 2.2f; m.p = at + d * Rand(10.f, 70.f) + Vec3(0.f, 0.f, Rand(-50.f, 26.f));
		const float speed = reach * k * 2.2f / (1.f - std::exp(-2.2f * m.life));
		m.v = d * speed + Vec3(0.f, 0.f, Rand(-60.f, 60.f));
		if (e == Element::Fire)
		{
			if (i % 5 == 0) { m.sheet = Sheet::Smoke; m.size = Rand(18.f, 34.f); m.grow = 90.f; m.c = {0.10f, 0.08f, 0.07f, 0.5f}; m.life *= 1.6f; }
			else { m.sheet = i % 5 < 3 ? Sheet::Glow : Sheet::Streak; m.size = m.sheet == Sheet::Glow ? Rand(10.f, 26.f) : 5.f; m.stretch = 0.05f; m.fall = -260.f; const float h = Rand(); m.c = {7.f, 1.6f + 1.8f * h, 0.25f + 0.4f * h, 0.8f}; }
		}
		else if (e == Element::Frost)
		{
			if (i % 2) { m.sheet = Sheet::Smoke; m.size = Rand(14.f, 30.f); m.grow = 70.f; m.c = {0.72f, 0.84f, 0.92f, 0.34f}; }
			else { m.sheet = i % 4 ? Sheet::Streak : Sheet::Glow; m.size = Rand(2.5f, 6.f); m.stretch = 0.03f; m.fall = 220.f; m.c = kIce; }
		}
		else
		{
			if (i % 3 == 0) { m.sheet = Sheet::Smoke; m.size = Rand(12.f, 26.f); m.grow = 60.f; m.c = {0.60f, 0.64f, 0.62f, 0.20f}; }
			else { m.sheet = Sheet::Streak; m.size = Rand(2.f, 4.5f); m.stretch = 0.09f; m.c = {1.5f, 2.1f, 1.9f, 0.7f}; }
		}
		motes.push_back(m);
	}
}
void Effects::Hoop(const Vec3& at, float r0, float r1, float life, float width, const Tint& c, const Vec3& n, float gap, float turn)
{
	Loop l; l.c = at; l.n = n; l.r0 = r0; l.r1 = r1; l.life = life; l.width = width; l.tint = c; l.gap = gap; l.turn = turn;
	if (loops.size() < 64) { loops.push_back(l); }
}

/** Step::Breath carries who breathes in its whole part and how hard in the rest. */
static float Effort(float v) { return v - std::floor(v); }

void Effects::Tick(float dt, const Game& g, const Cast& cast)
{
	clock += dt;
	const Vec3 up(0.f, 0.f, 1.f);
	for (const Cast::Hoof& h : cast.hooves)
	{
		// Water jumps up round a hoof, ahead of it most of all. Dry ground gives dust.
		const float k = Clamp01(h.speed / 1500.f) * Clamp(h.force, 0.4f, 1.3f);
		if (k < 0.12f) { continue; }
		if (h.on == Stuff::Mud || h.on == Stuff::Snow || (h.on == Stuff::Sand && !h.wet))
		{
			// Soft ground is thrown, not raised: clods, powder or a spray of sand behind the foot.
			const Tint c = h.on == Stuff::Mud ? Tint{0.060f, 0.045f, 0.034f, 0.9f} : h.on == Stuff::Snow ? Tint{0.72f, 0.77f, 0.82f, 0.8f} : Tint{0.40f, 0.33f, 0.24f, 0.7f};
			const Vec3 back = Norm(Flat(g.stride.vel), {1.f, 0.f, 0.f}) * -1.f;
			for (int i = 0; i < static_cast<int>(3.f + 11.f * k) && motes.size() < 900; ++i)
			{
				Mote m;
				const Vec3 out = YawDir(Rand(0.f, 360.f));
				m.p = h.pos + out * Rand(2.f, 9.f) + up * 3.f; m.v = out * Rand(30.f, 120.f) + back * (h.speed * Rand(0.02f, 0.16f)) + up * Rand(80.f, 150.f + 170.f * k);
				m.life = Rand(0.25f, 0.55f); m.size = h.on == Stuff::Mud ? Rand(1.2f, 3.4f) : Rand(0.8f, 2.f); m.fall = 980.f; m.drag = 0.6f; m.c = c;
				motes.push_back(m);
			}
			if (h.on != Stuff::Mud) { Puff(h.pos + up * 9.f, 1 + static_cast<int>(3.f * k), 18.f + 24.f * k, {c.r, c.g, c.b, 0.20f}, 90.f + 120.f * k); }
			continue;
		}
		if (!h.wet) { if (h.on != Stuff::Wood || h.force > 0.9f) { Puff(h.pos + up * 8.f, 1 + static_cast<int>(3.f * k), 16.f + 22.f * k, {kDust.r, kDust.g, kDust.b, kDust.a * 0.55f}, 90.f + 130.f * k); } continue; }
		const Vec3 way = Norm(Flat(g.stride.vel), {1.f, 0.f, 0.f});
		for (int i = 0; i < static_cast<int>(6.f + 22.f * k) && motes.size() < 900; ++i)
		{
			Mote m;
			const Vec3 out = YawDir(Rand(0.f, 360.f));
			m.p = h.pos + out * Rand(4.f, 9.f) + up * 3.f; m.v = out * Rand(60.f, 90.f + 170.f * k) + way * (h.speed * Rand(0.05f, 0.22f)) + up * Rand(90.f, 170.f + 240.f * k);
			m.life = Rand(0.22f, 0.5f); m.size = Rand(0.7f, 1.7f); m.fall = 1100.f; m.drag = 0.8f; m.stretch = 0.022f; m.c = {0.13f, 0.155f, 0.165f, 0.8f}; m.sheet = Sheet::Streak;
			motes.push_back(m);
		}
		Puff(h.pos + up * 10.f, 1 + static_cast<int>(2.f * k), 12.f + 13.f * k, {0.42f, 0.47f, 0.50f, 0.07f}, 80.f + 90.f * k);
		Hoop(h.pos + up * 1.5f, 8.f, 34.f + 26.f * k, 0.42f, 1.1f, {0.07f, 0.085f, 0.09f, 0.6f}, up);
	}
	for (const Event& e : g.events)
	{
		const Vec3 mid = e.pos + Vec3(0.f, 0.f, 110.f);
		if (ReedEvent(e, g) || DeltaEvent(e)) { continue; }
		PowerEvent(e, g);
		switch (e.type)
		{
		case Ev::Hit: Sparks(e.pos.z > g.stride.pos.z + 60.f ? e.pos : mid, e.dir, e.b ? 26 : 16, kSpark, 900.f, 5.f); break;
		case Ev::HeroHit: Sparks(e.pos, e.dir, 18, kDanger, 620.f, 6.f); break;
		case Ev::Block: Sparks(e.pos.z > g.stride.pos.z + 60.f ? e.pos : mid, -e.dir, 12, {6.f, 5.f, 3.8f, 1.f}, 700.f, 4.f); break;
		case Ev::Riposte:
			Sparks(e.pos, e.dir, 70, kGold, 1700.f, 8.f); Sparks(e.pos, -e.dir, 16, kSpark, 700.f, 5.f); Hoop(e.pos, 18.f, 260.f, 0.34f, 20.f, kGold, e.dir); Hoop(e.pos, 8.f, 120.f, 0.20f, 10.f, kSpark, e.dir);
			if (!softFlash) { Mote m; m.p = e.pos; m.life = 0.14f; m.size = 130.f; m.c = {7.f, 4.6f, 1.6f, 1.f}; motes.push_back(m); }
			break;
		case Ev::Parry:
			Sparks(e.pos, -e.dir, 40, {8.f, 8.5f, 8.f, 1.f}, 1250.f, 5.f);
			Hoop(e.pos, 10.f, 150.f, 0.26f, 10.f, kEcho, e.dir);
			if (!softFlash) { Mote m; m.p = e.pos; m.life = 0.10f; m.size = 95.f; m.c = {4.f, 5.f, 5.f, 1.f}; motes.push_back(m); }
			break;
		case Ev::GuardBreak: Sparks(mid, e.dir, 34, kGold, 1000.f, 7.f); Hoop(mid, 30.f, 210.f, 0.34f, 16.f, kGold, e.dir); break;
		case Ev::Reach:
			switch (static_cast<ReachCue>(e.a))
			{
			case ReachCue::Buckle: Sparks(e.pos, e.dir, 16, kGold, 600.f, 4.f); Hoop(e.pos, 8.f, 60.f, 0.35f, 5.f, kGold, e.dir); break;
			case ReachCue::Call: Sparks(e.pos, e.dir, 8, kSpark, 500.f, 3.f); break;
			case ReachCue::Bell: Hoop(e.pos, 60.f, 420.f, 0.9f, 7.f, kGold, e.dir); Hoop(e.pos, 30.f, 260.f, 0.6f, 5.f, kGold, e.dir); break;
			case ReachCue::Tie: Puff(e.pos, 5, 14.f, kDust, 90.f); Sparks(e.pos, e.dir, 6, kSpark, 400.f, 3.f); break;
			case ReachCue::Step: Puff(e.pos + up * 12.f, 4, 24.f, kDust, 220.f); break;
			case ReachCue::Dive: Hoop(e.pos, 20.f, 150.f, 0.4f, 9.f, kGold, e.dir); Sparks(e.pos, e.dir, 14, kGold, 700.f, 5.f); break;
			case ReachCue::Bank: Hoop(e.pos, 8.f, 110.f, 0.4f, 6.f, kGold, e.dir); Sparks(e.pos, e.dir, 18, kSpark, 900.f, 4.f); break;
			case ReachCue::Lane: Sparks(e.pos, e.dir, 10, kSpark, 900.f, 4.f); break;
			case ReachCue::Latch: Sparks(e.pos, up, 12, kGold, 400.f, 4.f); break;
			case ReachCue::Crash: Puff(e.pos + up * 30.f, 16, 60.f, kDust, 320.f); Sparks(e.pos + up * 20.f, up, 14, kSpark, 600.f, 5.f); break;
			default: break;
			}
			break;
		case Ev::Clack: Puff(e.pos, 4, 12.f, kDust, 60.f); break;
		case Ev::Kill: Puff(mid, 10, 46.f, {0.30f, 0.42f, 0.46f, 0.5f}, 150.f); Rise(e.pos, 26, 45.f, kEcho); break;
		case Ev::BossDown: Rise(e.pos, 120, 220.f, kGold); Hoop(e.pos + up * 6.f, 60.f, 1500.f, 1.4f, 60.f, kGold); break;
		case Ev::BossPhase: Hoop(e.pos + up * 8.f, 80.f, 900.f, 0.8f, 40.f, kDanger); Rise(e.pos, 60, 150.f, kDanger); break;
		case Ev::Telegraph:
			if (static_cast<Cue>(e.b) == Cue::LowBell || static_cast<Cue>(e.b) == Cue::Chant || static_cast<Cue>(e.b) == Cue::Inhale) { Hoop(e.pos, 140.f, 30.f, std::max(e.v * 0.8f, 0.3f), 7.f, kGold, up); }
			else if (e.a >= 0) { Sparks(e.pos, up, 5, {4.f, 3.6f, 2.8f, 1.f}, 180.f, 4.f); }
			break;
		case Ev::Dodged: if (e.b == 2) { break; } Puff(e.pos + up * 20.f, 3, 26.f, kDust, 200.f); Hoop(mid, 30.f, 90.f, 0.2f, 5.f, kEcho, e.dir); break;
		case Ev::Glint:
		{
			// On the weapon itself, two thirds of the way out, where the eye already is.
			Vec3 at = e.pos;
			if (const Body* b = cast.Find(Cast::kFoeKey + e.a); b && b->main != Gear::None && b->fade > 0.2f) { Vec3 p, q; b->anim.Blade(p, q); at = Mix(p, q, 0.68f); }
			const Tint c = e.b ? Tint{14.f, 1.2f, 0.7f, 1.f} : Tint{11.f, 10.f, 7.f, 1.f};
			glint = at;
			Mote m; m.p = at; m.life = softFlash ? 0.22f : 0.16f; m.size = softFlash ? 26.f : 44.f; m.c = c; motes.push_back(m);
			Hoop(at, 34.f, 5.f, 0.16f, 3.f, c, e.dir);
			Sparks(at, up, e.b ? 8 : 5, c, 240.f, 3.f);
			break;
		}
		case Ev::PerfectDodge:
			// A ring runs out from the place where he stood, and one closes on him.
			Hoop(e.pos + up * 5.f, 30.f, 460.f, 0.55f, 22.f, kEcho); Hoop(g.stride.pos + up * 100.f, 170.f, 40.f, 0.24f, 6.f, kEcho, up); Hoop(mid, 26.f, 120.f, 0.30f, 9.f, kIce, e.dir);
			Rise(e.pos, 30, 45.f, kEcho);
			if (!softFlash) { Mote m; m.p = mid; m.life = 0.12f; m.size = 120.f; m.c = {2.4f, 4.6f, 5.4f, 1.f}; motes.push_back(m); }
			break;
		case Ev::Tumble: Puff(e.pos + up * 14.f, 4 + 3 * e.b, 30.f + 8.f * static_cast<float>(e.b), kDust, 170.f); break;
		case Ev::Answer: Sparks(e.pos, e.dir, 44, kGold, 1300.f, 6.f); Hoop(e.pos, 16.f, 190.f, 0.30f, 14.f, kGold, e.dir); if (!softFlash) { Mote m; m.p = e.pos; m.life = 0.10f; m.size = 80.f; m.c = {6.f, 4.4f, 1.8f, 1.f}; motes.push_back(m); } break;
		case Ev::PincerStart: Hoop(e.pos + up * 6.f, 20.f, 120.f, 0.3f, 8.f, kEcho); break;
		case Ev::EchoHit: Sparks(mid, e.dir, 24, kEcho, 950.f, 5.f); break;
		case Ev::EchoSpawn: Rise(e.pos, 10, 40.f, e.b == 1 ? kGold : kEcho); break;
		case Ev::AwakenStart: Hoop(e.pos + up * 6.f, 40.f, 620.f, 0.7f, 34.f, BladeTint(static_cast<Weapon>(std::clamp(e.a, 0, kWeapons - 1)))); Rise(e.pos, 70, 90.f, BladeTint(static_cast<Weapon>(std::clamp(e.a, 0, kWeapons - 1)))); break;
		case Ev::AwakenEnd: Rise(e.pos, 24, 60.f, kEcho); break;
		case Ev::HealDone: Rise(e.pos, 34, 50.f, kHeal); break;
		case Ev::Art: if (e.a >= 0) { Hoop(e.pos + up * 6.f, 20.f, std::max(e.v, 90.f), 0.45f, 10.f, kViolet); Rise(Len2D(e.dir) > 1.f ? e.dir : e.pos, 18, 60.f, kViolet); } else if (e.v > 0.f) { Hoop(e.pos + up * 6.f, 16.f, e.v, 0.4f, 7.f, kEcho); } break;
		case Ev::Mark: Hoop(mid, 70.f, 24.f, 0.4f, 6.f, kViolet, up); break;
		case Ev::Reveal: case Ev::HymnBreak: Hoop(mid, 20.f, 200.f, 0.5f, 10.f, kViolet, up); break;
		case Ev::PropHit: if (e.tag == std::string_view("gust") || e.tag == std::string_view("place") || e.tag == std::string_view("song") || e.tag == std::string_view("bolt")) { break; } Sparks(e.pos, up, 14, kSpark, 700.f, 6.f); break;
		case Ev::PropBroken: Sparks(mid, up, 40, kSpark, 1100.f, 8.f); Puff(e.pos + up * 60.f, 12, 70.f, kDust, 260.f); break;
		case Ev::Expose: Hoop(mid, 40.f, 180.f, 0.6f, 8.f, kGold, up); break;
		case Ev::Eruption: case Ev::Floor: Rise(e.pos, 46, 130.f, {7.f, 2.2f, 0.5f, 1.f}); Puff(e.pos, 10, 80.f, {0.16f, 0.13f, 0.12f, 0.5f}, 300.f); break;
		case Ev::Wave: Hoop(e.pos + up * 8.f, 40.f, 260.f, 0.4f, 18.f, BladeTint(g.duel.hero.Current())); break;
		case Ev::Volley: Sparks(e.pos + up * 40.f, up, 16, {4.f, 3.8f, 3.f, 1.f}, 600.f, 5.f); break;
		case Ev::Deflect: Sparks(e.pos, e.dir, 14, kIce, 800.f, 4.f); break;
		case Ev::CopyBurst: Puff(mid, 12, 60.f, {0.5f, 0.38f, 0.6f, 0.5f}, 220.f); break;
		case Ev::Rewind: case Ev::DecoySwap: case Ev::Chain: Rise(e.pos, 20, 50.f, kEcho); break;
		case Ev::LastCrossing: Hoop(e.pos + up * 6.f, 500.f, 30.f, 0.9f, 22.f, kEcho); Rise(e.pos, 60, 80.f, kEcho); break;
		case Ev::HeroDown: Rise(e.pos, 60, 60.f, {2.f, 2.4f, 2.6f, 1.f}); break;
		case Ev::Cast:
			switch (static_cast<Element>(e.a))
			{
			case Element::Lightning: Sparks(e.pos, e.dir, 14, {3.2f, 5.2f, 9.f, 1.f}, 700.f, 3.f); break;
			case Element::Fire: Fan(e.pos, DirYaw(e.dir), 70.f, 420.f, Element::Fire); break;
			case Element::Frost: Fan(e.pos, DirYaw(e.dir), 42.f, 560.f, Element::Frost); break;
			case Element::Wind: Fan(e.pos, DirYaw(e.dir), 58.f, 650.f, Element::Wind); for (int i = 1; i < 4; ++i) { Hoop(e.pos + e.dir * (150.f * static_cast<float>(i)), 30.f, 90.f + 60.f * static_cast<float>(i), 0.3f + 0.07f * static_cast<float>(i), 6.f, {1.4f, 2.0f, 1.8f, 0.6f}, e.dir, 90.f, 200.f); } break;
			default: break;
			}
			break;
		case Ev::Bolt:
			if (bolts.size() < 12) { Bolt l; l.a = e.pos; l.b = e.pos + e.dir; l.life = e.a ? 0.13f : 0.17f; l.wide = e.a ? 4.f : 7.f; l.dice = static_cast<uint32_t>(Rand() * 60000.f); bolts.push_back(l); }
			Sparks(e.pos + e.dir, -Norm(e.dir), e.a ? 14 : 26, {4.f, 6.f, 9.5f, 1.f}, 820.f, 4.f);
			break;
		case Ev::Burst:
		{
			const bool cold = static_cast<Element>(e.a) == Element::Frost;
			const Tint c = cold ? kIce : static_cast<Element>(e.a) == Element::Fire ? Tint{8.f, 2.6f, 0.5f, 1.f} : ElementTint(static_cast<Element>(e.a));
			Hoop(e.pos, 30.f, std::max(e.v, 120.f), 0.42f, 18.f, c, up); Sparks(e.pos, up, 40, c, 1000.f, 6.f);
			if (cold) { Puff(e.pos, 10, 40.f, {0.76f, 0.86f, 0.94f, 0.45f}, 260.f); } else { Puff(e.pos, 8, 50.f, {0.14f, 0.11f, 0.10f, 0.5f}, 220.f); }
			break;
		}
		case Ev::Burn: Rise(e.pos - up * 30.f, 6, 26.f, {7.f, 2.2f, 0.4f, 1.f}); Puff(e.pos + up * 40.f, 1, 16.f, {0.12f, 0.10f, 0.10f, 0.4f}, 50.f); break;
		case Ev::Omen:
			if (static_cast<Omen>(e.a) != Omen::Birds) { break; }
			// They go up together and then each its own way, out of whatever walks below them.
			for (int i = 0; i < 11 && motes.size() < 1100; ++i)
			{
				Mote m;
				const Vec3 out = Ball();
				m.p = e.pos + Vec3(out.x * 340.f, out.y * 340.f, 120.f + 90.f * Rand()); m.v = Vec3(out.x * 260.f, out.y * 260.f, Rand(330.f, 560.f)) + YawRight(DirYaw(e.dir)) * 330.f;
				m.life = Rand(4.2f, 6.f); m.size = Rand(17.f, 25.f); m.drag = 0.10f; m.flap = Rand(4.5f, 6.5f); m.c = {0.05f, 0.055f, 0.065f, 0.95f}; m.sheet = Sheet::Smoke;
				motes.push_back(m);
			}
			break;
		case Ev::Thunder:
			if (e.a != 0 || bolts.size() >= 12) { break; }
			{
				Bolt l;
				l.b = Flat(e.pos); l.a = l.b + Vec3(24000.f * (Rand() - 0.5f), 24000.f * (Rand() - 0.5f), 60000.f); l.life = 0.34f; l.wide = 40.f + e.v * 0.12f; l.rough = 2600.f; l.dice = static_cast<uint32_t>(Rand() * 60000.f);
				bolts.push_back(l); sheet = 1.f;
			}
			break;
		case Ev::Bang: Sparks(e.pos, e.dir, 20, {9.f, 5.f, 1.6f, 1.f}, 1100.f, 6.f); Puff(e.pos + e.dir * 40.f, 9, 26.f, {0.62f, 0.62f, 0.60f, 0.5f}, 220.f); break;
		case Ev::Report:
		{
			// Fire from the pan and from the muzzle, then smoke that the wind takes away.
			const Vec3 way = Norm(e.dir, {1.f, 0.f, 0.f});
			glare = 1.f; glareAt = e.pos;
			Sparks(e.pos + way * 10.f, way, softFlash ? 14 : 34, {9.f, 4.4f, 1.2f, softFlash ? 0.6f : 1.f}, 1500.f, 5.f);
			if (!softFlash) { Mote m; m.p = e.pos + way * 24.f; m.life = 0.07f; m.size = 74.f; m.c = {12.f, 6.5f, 2.2f, 1.f}; motes.push_back(m); }
			Smoke(e.pos, way, 26, 1.f); Smoke(e.pos - way * 62.f + up * 6.f, up, 7, 0.55f);
			break;
		}
		case Ev::Loose: if (static_cast<Style>(e.b) == Style::Tube) { Puff(e.pos, 1, 8.f, {0.6f, 0.62f, 0.62f, 0.12f}, 60.f); } break;
		case Ev::Load: if (e.b == 0 && (e.a < 0 || GetRanged(static_cast<Weapon>(std::clamp(e.a, 0, kWeapons - 1))).style == Style::Musket)) { Puff(e.pos + up * 30.f + e.dir * 30.f, 2, 7.f, {0.10f, 0.10f, 0.11f, 0.4f}, 40.f); } break;
		case Ev::Stick:
			if (e.b == 0) { Puff(e.pos + e.dir * 3.f, 3, 9.f, {kDust.r, kDust.g, kDust.b, 0.4f}, 90.f); Sparks(e.pos, e.dir, 5, {2.6f, 2.0f, 1.4f, 1.f}, 380.f, 3.f); }
			else if (e.b == 2) { Hoop(e.pos, 4.f, 26.f, 0.22f, 2.f, {2.4f, 2.6f, 2.6f, 0.8f}, Norm(e.dir, up)); }
			else if (e.b == 3) { Sparks(e.pos, e.dir, 9, kSpark, 520.f, 3.f); }
			break;
		case Ev::Infuse:
			if (e.a >= 0) { Rise(e.pos - up * 30.f, 14, 16.f, ElementTint(static_cast<Element>(e.a))); Hoop(e.pos, 34.f, 8.f, 0.3f, 4.f, ElementTint(static_cast<Element>(e.a)), Norm(e.dir, up)); }
			else if (e.b) { Hoop(e.pos, 50.f, 10.f, 0.4f, 5.f, kEcho, up); }
			break;
		case Ev::Sign: ArmEvent(e, g); break;
		case Ev::Footstep: Hoop(e.pos + up * 3.f, 8.f, 70.f, 0.7f, 5.f, {1.6f, 2.0f, 2.6f, 1.f}); break;
		default: break;
		}
	}
	for (const StepEvent& s : g.steps)
	{
		switch (s.type)
		{
		case Step::Jump: Puff(s.pos, 3, 18.f, kDust, 120.f); break;
		case Step::Land: Puff(s.pos, 5, 24.f, kDust, 170.f); break;
		case Step::HardLand: Puff(s.pos, 14, 44.f, kDust, 320.f); break;
		case Step::Roll: Puff(s.pos, 7, 26.f, kDust, 200.f); break;
		case Step::PerfectRoll: Puff(s.pos, 7, 26.f, kDust, 200.f); Hoop(s.pos + up * 5.f, 20.f, 130.f, 0.3f, 6.f, kEcho); break;
		case Step::WallKick: case Step::WallRun: Puff(s.pos + up * 40.f, 6, 24.f, kDust, 200.f); break;
		case Step::Slide: Puff(s.pos, 5, 26.f, kDust, 120.f); break;
		case Step::Dash: Hoop(s.pos + up * 95.f, 30.f, 130.f, 0.28f, 8.f, kEcho, Norm(g.stride.vel)); Rise(s.pos, 10, 40.f, kEcho); break;
		case Step::Cloud: Hoop(s.pos, 20.f, 180.f, 0.5f, 14.f, kEcho); break;
		case Step::Hook: Sparks(s.pos + up * 110.f, g.stride.vel, 12, kGold, 500.f, 4.f); break;
		case Step::Mount: Puff(s.pos, 5, 22.f, kDust, 120.f); break;
		case Step::Dismount: Puff(s.pos, 5, 24.f, kDust, 150.f); break;
		case Step::Rear: Puff(s.pos + YawDir(g.steed.yaw) * 150.f + up * 150.f, 5, 12.f, {0.80f, 0.86f, 0.88f, 0.35f}, 70.f); break;
		case Step::Shy: Puff(s.pos + up * 6.f, 6, 24.f, kDust, 150.f); break;
		case Step::Breath:
			// Seen in the cold, and anywhere once the animal is working hard.
			if (World::RegionAt(s.pos) == Region::WhiteCrown || Effort(s.v) > 0.42f) { Puff(s.pos, 2 + static_cast<int>(3.f * Effort(s.v)), 9.f + 9.f * Effort(s.v), {0.80f, 0.86f, 0.88f, 0.10f + 0.16f * Effort(s.v)}, 40.f); }
			break;
		case Step::Splash:
			// Each step of somebody who wades, or the whole of her at once.
			if (s.v < 1.f) { Puff(s.pos, 3, 13.f, {0.55f, 0.66f, 0.70f, 0.4f}, 170.f); Hoop(s.pos + up * 2.f, 10.f, 75.f, 0.8f, 4.f, {0.6f, 0.85f, 0.95f, 0.5f}); break; }
			Puff(s.pos, 12, 34.f, {0.55f, 0.66f, 0.70f, 0.5f}, 320.f); Hoop(s.pos + up * 2.f, 20.f, 160.f, 0.7f, 8.f, {0.8f, 1.1f, 1.2f, 0.7f}); break;
		default: break;
		}
	}

	// Blade trails follow whatever the pose did, so they always match the hand.
	for (Trail& t : trails) { t.live = false; for (float& a : t.age) { a += dt; } }
	for (const std::unique_ptr<Body>& b : cast.bodies)
	{
		if (b->pose.act != Act::Attack || !b->pose.move || b->main == Gear::None || b->fade < 0.2f) { continue; }
		const Move& m = *b->pose.move;
		if (b->pose.t < m.FirstHit() - 0.10f || b->pose.t > m.LastHit() + 0.08f) { continue; }
		Trail* t = nullptr;
		for (Trail& k : trails) { if (k.key == b->key) { t = &k; } }
		if (!t) { trails.emplace_back(); t = &trails.back(); t->key = b->key; }
		t->live = true; t->idle = 0.f;
		t->tint = b->veil == Veil::Echo ? kEcho : (b->key == Cast::kHeroKey ? BladeTint(g.duel.hero.Current()) : (m.Unblockable() ? kDanger : Tint{0.9f, 0.85f, 0.8f, 1.f}));
		if (b->key == Cast::kHeroKey && b->awake > 0.f) { t->tint = {t->tint.r * 1.8f, t->tint.g * 1.8f, t->tint.b * 1.8f, 1.f}; }
		Vec3 p, q;
		b->anim.Blade(p, q);
		float broad = 0.45f;
		t->linger = 0.16f;
		if (b->key == Cast::kHeroKey && static_cast<int>(g.duel.hero.Current()) > kBosses) { const Accent& a = SheetOf(g.duel.hero.Current()).accent; broad = a.broad; t->linger = a.linger; }
		if (t->a.empty() || Dist(t->b.back(), q) > 4.f) { t->a.push_back(Mix(p, q, 1.f - broad)); t->b.push_back(q); t->age.push_back(0.f); }
	}
	for (size_t i = 0; i < trails.size();)
	{
		Trail& t = trails[i];
		size_t cut = 0;
		while (cut < t.age.size() && t.age[cut] > t.linger) { ++cut; }
		if (cut) { const ptrdiff_t c = static_cast<ptrdiff_t>(cut); t.a.erase(t.a.begin(), t.a.begin() + c); t.b.erase(t.b.begin(), t.b.begin() + c); t.age.erase(t.age.begin(), t.age.begin() + c); }
		if (!t.live && t.age.empty()) { trails[i] = std::move(trails.back()); trails.pop_back(); continue; }
		++i;
	}

	const Hero& h = g.duel.hero;
	const SignMemory& waits = g.duel.memory[static_cast<int>(h.Current())];
	hot = h.act == Act::Dead ? 0.f : Clamp01(waits.armed / 0.4f);
	if (hot > 0.f) { hot = 0.f; for (const std::unique_ptr<Body>& b : cast.bodies) { if (b->key == Cast::kHeroKey && b->main != Gear::None && b->fade > 0.2f) { b->anim.Blade(edge[0], edge[1]); hot = Clamp01(waits.armed / 0.4f); } } }
	sheet = std::max(0.f, sheet - dt * 3.2f);
	drip += dt;
	while (drip > 0.05f)
	{
		drip -= 0.05f;
		DeltaTick(g, cast);
		ArmTick(g);
		PowerDrip(g);
		if (h.awake > 0.f) { Rise(h.pos, 3, 55.f, BladeTint(h.awakeWeapon)); }
		if (g.stride.gait == Gait::Cloud) { Puff(h.pos, 1, 30.f, {0.6f, 0.8f, 0.85f, 0.35f}, 60.f); Rise(h.pos, 1, 30.f, kEcho); }
		if (g.stride.gait == Gait::Slide) { Puff(h.pos, 1, 22.f, kDust, 80.f); }
		if (h.act == Act::Heal) { Rise(h.pos, 1, 40.f, kHeal); }
		for (const Prop& p : g.duel.props)
		{
			// Steam has to be thick enough to believe in, so it is fed for as long as it hides her.
			if (p.kind == PropKind::Steam && p.life > 0.4f) { for (int i = 0; i < 3; ++i) { Puff(p.pos + YawDir(Rand(0.f, 360.f)) * (p.radius * std::sqrt(Rand())) + up * Rand(20.f, 200.f), 1, 95.f, {0.74f, 0.79f, 0.82f, 0.34f}, 40.f); } }
			if (p.kind == PropKind::Ember) { Rise(p.pos + YawDir(Rand(0.f, 360.f)) * (p.radius * Rand()), 1, 24.f, {7.f, 2.2f, 0.4f, 1.f}); }
		}
		if (g.duel.knack.sheet > 0.f) { Rise(h.pos, 1, 60.f, {0.5f, 1.5f, 2.4f, 0.9f}); }
		if (h.act == Act::Charge) { Rise(h.pos + up * 90.f, 1, 30.f, BladeTint(h.Current())); }
		for (const Fighter& f : g.duel.foes) { if (f.IsBoss() && f.act != Act::Dead && Dist(f.pos, h.pos) < 6000.f && g.duel.boss.phase > 0) { Rise(f.pos, 1, f.radius * 1.4f, kGold); } }
		for (const std::unique_ptr<Body>& b : cast.bodies) { if (b->veil == Veil::Pale && Rand() < 0.35f) { Rise(b->pose.pos, 1, 30.f, {0.9f, 1.8f, 2.0f, 0.7f}); } }
	}

	glare = std::max(0.f, glare - dt / 0.11f);
	const Vec3 air = g.wind * 0.6f + Vec3(34.f, 52.f, 6.f);
	for (size_t i = 0; i < motes.size();)
	{
		Mote& m = motes[i];
		m.age += dt;
		if (m.age >= m.life) { m = motes.back(); motes.pop_back(); continue; }
		m.v.z -= m.fall * dt; m.v *= std::exp(-m.drag * dt); m.p += (m.v + air * (m.drift * Clamp01(m.age * 2.f))) * dt; m.size += m.grow * dt;
		++i;
	}
	for (size_t i = 0; i < bolts.size();) { bolts[i].age += dt; if (bolts[i].age >= bolts[i].life) { bolts[i] = bolts.back(); bolts.pop_back(); } else { ++i; } }
	for (size_t i = 0; i < threads.size();) { threads[i].age += dt; if (threads[i].age >= threads[i].life) { threads[i] = threads.back(); threads.pop_back(); } else { ++i; } }
	for (size_t i = 0; i < loops.size();) { loops[i].age += dt; if (loops[i].age >= loops[i].life) { loops[i] = loops.back(); loops.pop_back(); } else { ++i; } }
}

void Effects::Dot3(Sheet s, const Vec3& p, float size, const Tint& c, const Vec3& right, const Vec3& up)
{
	const int k = static_cast<int>(s);
	if (quads[k].size() >= kQuads[k] * 4) { return; }
	const Vec3 r = right * size, u = up * size;
	quads[k].push_back({p - r + u, {0.f, 0.f}, c}); quads[k].push_back({p + r + u, {1.f, 0.f}, c}); quads[k].push_back({p + r - u, {1.f, 1.f}, c}); quads[k].push_back({p - r - u, {0.f, 1.f}, c});
}
void Effects::Line(const Vec3& a, const Vec3& b, float width, const Tint& c, const Vec3& eye)
{
	std::vector<FxVertex>& q = quads[1];
	if (q.size() >= kQuads[1] * 4) { return; }
	const Vec3 side = Norm(Cross(b - a, Mix(a, b, 0.5f) - eye), {0.f, 0.f, 1.f}) * width;
	q.push_back({a - side, {0.f, 0.f}, c}); q.push_back({a + side, {0.f, 1.f}, c}); q.push_back({b + side, {1.f, 1.f}, c}); q.push_back({b - side, {1.f, 0.f}, c});
}
void Effects::Circle(const Vec3& c, const Vec3& n, float r, float width, const Tint& t, const Vec3& eye, float gap, float turn)
{
	if (r < 1.f) { return; }
	const Vec3 a = Norm(std::fabs(n.z) > 0.9f ? Cross(n, Vec3(1.f, 0.f, 0.f)) : Cross(n, Vec3(0.f, 0.f, 1.f))), b = Cross(n, a);
	const int steps = std::clamp(static_cast<int>(r / 14.f), 18, 56);
	const float span = 360.f - gap;
	std::vector<FxVertex>& q = quads[1];
	const bool flat = std::fabs(n.z) > 0.9f;
	for (int i = 0; i < steps && q.size() < kQuads[1] * 4; ++i)
	{
		const float u0 = (turn + span * static_cast<float>(i) / static_cast<float>(steps)) * kDeg, u1 = (turn + span * static_cast<float>(i + 1) / static_cast<float>(steps)) * kDeg;
		const Vec3 d0 = a * std::cos(u0) + b * std::sin(u0), d1 = a * std::cos(u1) + b * std::sin(u1);
		if (!flat) { Line(c + d0 * r, c + d1 * r, width, t, eye); continue; }
		q.push_back({c + d0 * (r - width), {0.f, 0.f}, t}); q.push_back({c + d0 * (r + width), {0.f, 1.f}, t}); q.push_back({c + d1 * (r + width), {1.f, 1.f}, t}); q.push_back({c + d1 * (r - width), {1.f, 0.f}, t});
	}
}

/** A thin white core that breaks its line, redrawn three times while it lives, with side branches that die early. */
void Effects::Forked(const Bolt& l, const Vec3& eye)
{
	const float k = l.age / l.life, far_ = Dist(l.a, l.b);
	if (far_ < 1.f) { return; }
	const uint32_t beat = l.dice * 131u + static_cast<uint32_t>(l.age * 45.f) * 977u;
	const Vec3 dir = (l.b - l.a) * (1.f / far_), side = Norm(Cross(dir, Vec3(0.f, 0.f, 1.f)), {0.f, 1.f, 0.f}), rise = Cross(side, dir);
	const int n = std::clamp(static_cast<int>(far_ / 55.f), 5, 26);
	const auto At = [&](int i, uint32_t salt) { const float u = static_cast<float>(i) / static_cast<float>(n), w = std::min(1.f, 5.f * std::min(u, 1.f - u)) * std::min(far_ * 0.07f, l.rough); return Mix(l.a, l.b, u) + side * ((Hash(beat + salt + static_cast<uint32_t>(i) * 7u) - 0.5f) * 2.f * w) + rise * ((Hash(beat + salt + static_cast<uint32_t>(i) * 13u + 5u) - 0.5f) * 2.f * w); };
	const float a = (1.f - k) * (softFlash ? 0.5f : 1.f);
	Vec3 last = l.a;
	for (int i = 1; i <= n; ++i)
	{
		const Vec3 p = i == n ? l.b : At(i, 0u);
		Line(last, p, l.wide * 3.4f, {0.55f, 1.1f, 2.6f, 0.45f * a}, eye);
		Line(last, p, l.wide, {8.f, 9.5f, 12.f, a}, eye);
		if (i < n && Hash(beat + static_cast<uint32_t>(i) * 31u) > 0.70f && k < 0.6f)
		{
			Vec3 q = p; Vec3 d = Norm(dir + side * (Hash(beat + static_cast<uint32_t>(i) * 41u) - 0.5f) * 2.4f + rise * (Hash(beat + static_cast<uint32_t>(i) * 43u) - 0.5f) * 2.4f);
			for (int j = 0; j < 3; ++j) { const Vec3 z = q + d * ((22.f + 20.f * Hash(beat + static_cast<uint32_t>(i * 7 + j))) * l.rough / 46.f); Line(q, z, l.wide * (0.6f - 0.15f * static_cast<float>(j)), {4.f, 5.5f, 9.f, a * 0.8f}, eye); q = z; d = Norm(d + side * (Hash(beat + static_cast<uint32_t>(i * 11 + j)) - 0.5f)); }
		}
		last = p;
	}
}

/** Feet, hooves, paws and wheels in soft ground, and the last signs of a hunter. */
void Effects::Marks(const Vec3& eye, const Game& g)
{
	const auto Press = [&](const Vec3& p, float yaw, float wide, float along, const Tint& c)
	{
		// Flat on the slope it was made on.
		const Vec3 f = YawDir(yaw), r = YawRight(yaw);
		const auto High = [&](const Vec3& q) { return g.world->MeshHeight(q.x, q.y); };
		const Vec3 up = Norm(f * 40.f + Vec3(0.f, 0.f, High(p + f * 20.f) - High(p - f * 20.f))), side = Norm(r * 40.f + Vec3(0.f, 0.f, High(p + r * 20.f) - High(p - r * 20.f)));
		Dot3(Sheet::Smoke, Vec3(p.x, p.y, High(p) + 2.5f), 1.f, c, side * wide, up * along);
	};
	const auto Shape_ = [&](const Vec3& p, float yaw, int kind, float left)
	{
		const bool snow = World::GroundMat(p.x, p.y, p.z, 1.f) == Mat::Snow;
		const Tint c = snow ? Tint{0.34f, 0.42f, 0.52f, 0.75f * left} : Tint{0.045f, 0.035f, 0.028f, 0.85f * left};
		static constexpr float wide[] = {8.f, 10.f, 8.f, 5.f}, along[] = {17.f, 11.f, 9.f, 95.f};
		const size_t k = static_cast<size_t>(std::clamp(kind, 0, 3));
		Press(p, yaw, wide[k], along[k], c);
		if (kind == 2) { for (const float s : {-1.f, 1.f}) { Press(p + YawDir(yaw + s * 26.f) * 11.f, yaw, 3.4f, 5.f, c); } }
	};
	for (const Print& m : g.tracks) { if (Dist2D(m.pos, eye) < 2600.f && quads[2].size() < kQuads[2] * 2) { Shape_(m.pos, m.yaw, m.kind, 1.f - m.wear); } }
	for (size_t i = 0; i < g.roads.clues.size(); ++i)
	{
		const Traffic::Clue& c = g.roads.clues[i];
		if (Dist2D(c.pos, eye) > 4500.f || !g.ClueShown(c)) { continue; }
		const float yaw = 57.f * static_cast<float>(i);
		if (c.kind == 2) { for (int k = -4; k < 5; ++k) { const float s = static_cast<float>(k); Shape_(c.pos + YawDir(yaw) * (62.f * s) + YawRight(yaw) * (k % 2 ? 15.f : -15.f), yaw + 5.f * std::sin(s), 2, 1.f); } }
		Dot3(Sheet::Glow, c.pos + Vec3(0.f, 0.f, c.kind == 0 ? 150.f : 30.f), 17.f * (0.7f + 0.3f * std::sin(clock * 2.4f + yaw)), {2.6f, 1.2f, 0.7f, 0.7f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f});
	}
}

void Effects::Build(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g)
{
	for (std::vector<FxVertex>& q : quads) { q.clear(); }
	const Vec3 lift(0.f, 0.f, 7.f), flat(0.f, 0.f, 1.f);

	// Cues first: they must never be the ones cut when a sheet is full.
	if (const Fighter* f = g.duel.OpenFoe())
	{
		// A glint over the chest of the one who stands open. It shrinks as his moment runs out.
		const float left = Clamp01(f->opened / g.duel.OpenSpan(*f)), beat = 0.85f + 0.15f * std::sin(clock * 26.f), k = (softFlash ? 0.5f : 1.f) * beat, tall = f->height * 0.62f;
		const Vec3 at = f->pos + Vec3(0.f, 0.f, tall) + Norm(eye - f->pos - Vec3(0.f, 0.f, tall)) * (f->radius + 12.f), span = (right + up) * (tall * (0.22f + 0.30f * left)), across = (right - up) * (tall * (0.22f + 0.30f * left));
		Dot3(Sheet::Glow, at, tall * (0.24f + 0.16f * left) * beat, {kGold.r * k, kGold.g * k, kGold.b * k, 1.f}, right, up);
		Line(at - span, at + span, 3.2f, {kGold.r * k, kGold.g * k, kGold.b * k, 1.f}, eye); Line(at - across, at + across, 3.2f, {kGold.r * k, kGold.g * k, kGold.b * k, 1.f}, eye);
	}
	for (const Fighter& f : g.duel.foes)
	{
		if (f.act != Act::Attack || !f.mv || f.hidden) { continue; }
		for (const Strike& s : f.mv->strikes)
		{
			const bool bad = (s.flags & SF_Unblockable) != 0;
			const Tint t = bad ? kDanger : kGold;
			if (s.shape == Shape::Ring && f.t > s.t0 - 0.55f && f.t < s.t1)
			{
				const float k = Clamp01((f.t - s.t0) / std::max(s.t1 - s.t0, 0.01f));
				Circle(f.pos + lift, flat, Lerp(std::max(s.inner, 40.f), s.reach, k), f.t < s.t0 ? 5.f : std::max(s.width * 0.35f, 16.f), Fade(t, f.t < s.t0 ? 0.5f : 1.f), eye);
			}
			if (s.shape == Shape::Disc && f.t > s.t0 - 0.7f && f.t < s.t1)
			{
				const Vec3 at = f.pos + YawDir(f.yaw) * s.a0 + lift;
				Circle(at, flat, s.reach, 6.f, t, eye);
				Circle(at, flat, s.reach * Clamp01(1.f - (s.t0 - f.t) / 0.7f), 4.f, Fade(t, 0.6f), eye);
			}
		}
	}
	ReedDraw(eye, right, up, g);
	Delta(eye, right, up, g);
	ArmDraw(eye, right, up, g);
	for (const Prop& p : g.duel.props)
	{
		if (!p.alive || p.life <= 0.f) { continue; }
		if (p.kind == PropKind::RainMark) { Circle(p.pos + lift, flat, p.radius, 8.f, BladeTint(Weapon::HushBow), eye); Circle(p.pos + lift, flat, p.radius * Clamp01(1.f - p.life / 1.2f), 4.f, BladeTint(Weapon::HushBow), eye); }
		if (p.kind == PropKind::Ember) { Circle(p.pos + lift, flat, p.radius, 5.f, Fade({6.f, 2.0f, 0.4f, 0.8f}, Clamp01(p.life)), eye); }
		if (p.kind == PropKind::SaltWard) { Circle(p.pos + lift, flat, p.radius, 9.f, {3.2f, 3.2f, 3.0f, 0.9f}, eye); Circle(p.pos + lift, flat, p.radius * 0.94f, 3.f, {2.f, 2.f, 1.9f, 0.6f}, eye, 40.f, clock * 40.f); }
		if ((p.kind == PropKind::Vent || p.kind == PropKind::ChainLink || p.kind == PropKind::WebAnchor) && p.open) { Circle(p.pos + Vec3(0.f, 0.f, p.height * 0.5f), Norm(eye - p.pos), p.radius * 1.25f, 5.f, kGold, eye, 60.f, clock * 90.f); }
		if (p.kind == PropKind::WireAnchor) { for (const Prop& q : g.duel.props) { if (q.alive && q.kind == PropKind::WireAnchor && q.id == p.order) { Line(p.pos + Vec3(0.f, 0.f, 90.f), q.pos + Vec3(0.f, 0.f, 90.f), 3.f, BladeTint(Weapon::SpindleKnives), eye); } } }
	}
	for (const Shot& s : g.duel.shots)
	{
		if (s.lure) { Dot3(Sheet::Glow, s.pos, 5.f, {0.30f, 0.30f, 0.28f, 0.8f}, right, up); continue; }
		if (s.wait > 0.f) { continue; }
		if (s.hero && s.arm != Weapon::Count && !s.wave)
		{
			// Her own arrows are things, not lights: a pale line behind them, and colour only when they carry some.
			const bool ball = GetRanged(s.arm).style == Style::Musket;
			// A bow with an accent of its own colours that line, and `broad` and `linger` draw it wider and longer.
			const Accent& a = SheetOf(s.arm).accent;
			const Tint c = s.infused ? ElementTint(s.element) : s.echo ? kEcho : a.own ? Tint{a.trail.r * 0.5f, a.trail.g * 0.5f, a.trail.b * 0.5f, s.prime ? 0.55f : 0.4f} : ball ? Tint{5.f, 3.2f, 1.6f, 0.9f} : s.prime ? Tint{1.5f, 1.45f, 1.3f, 0.5f} : Tint{0.75f, 0.74f, 0.7f, 0.34f};
			Line(s.pos - s.vel * ((ball ? 0.022f : 0.045f) * (a.own ? a.linger / 0.16f : 1.f)), s.pos, (ball ? 2.4f : s.infused ? 4.f : 1.8f) * (a.own ? a.broad / 0.45f : 1.f), c, eye);
			if (s.infused || s.echo) { Dot3(Sheet::Glow, s.pos, 15.f, c, right, up); }
			continue;
		}
		const Tint t = (s.flags & SF_Unblockable) ? kDanger : (s.hero ? (s.echo ? kEcho : BladeTint(g.duel.hero.Current())) : (s.spirit ? kViolet : kGold));
		if (s.wave) { const Vec3 side = YawRight(DirYaw(s.vel)) * s.radius; Line(s.pos - side + lift, s.pos + side + lift, 26.f, t, eye); Line(s.pos - side * 0.7f - s.vel * 0.05f + lift, s.pos + side * 0.7f - s.vel * 0.05f + lift, 14.f, Fade(t, 0.5f), eye); continue; }
		Dot3(Sheet::Glow, s.pos, std::max(s.radius * 1.3f, 16.f), t, right, up);
		Line(s.pos - s.vel * 0.07f, s.pos, std::max(s.radius * 0.5f, 5.f), Fade(t, 0.7f), eye);
	}
	// The match on a soldier's lock. It brightens until the shot, so that it can be seen from far off when to step aside.
	for (const Fighter& f : g.duel.foes)
	{
		if (f.kind != Foe::Musketeer || f.act != Act::Attack || !f.mv || f.t >= f.mv->FirstHit()) { continue; }
		const float k = Clamp01(f.t / std::max(f.mv->FirstHit(), 0.05f));
		const Vec3 lock = f.pos + Vec3(0.f, 0.f, f.height * 0.80f) + YawDir(f.yaw) * 42.f + YawRight(f.yaw) * 10.f;
		Dot3(Sheet::Glow, lock, 5.f + 17.f * k * k, {9.f, 3.2f, 0.7f, 0.5f + 0.5f * k}, right, up);
	}
	if (g.duel.hero.infuse > 0.f && g.duel.hero.act == Act::Aim) { Dot3(Sheet::Glow, g.duel.hero.pos + Vec3(0.f, 0.f, g.Riding() ? 236.f : 142.f) + YawDir(g.duel.hero.yaw) * 62.f, 13.f + 3.f * std::sin(clock * 11.f), ElementTint(g.duel.hero.infused), right, up); }
	// The unblockable warning is used for nothing else: two broken vermilion hoops, upright, turning against each other
	// and closing until the blow lands. It follows the attack itself, so it is right at any speed and any setting.
	for (const Fighter& f : g.duel.foes)
	{
		if (f.act != Act::Attack || !f.mv || !f.mv->Unblockable() || f.t >= f.mv->FirstHit()) { continue; }
		const float k = Clamp01(f.t / std::max(f.mv->FirstHit(), 0.05f)), size = 1.f + Clamp01((f.height - 180.f) / 300.f);
		for (int i = 0; i < 2; ++i) { Circle(f.pos + Vec3(0.f, 0.f, f.height * 0.8f), YawDir(f.yaw), Lerp(170.f - 40.f * static_cast<float>(i), 60.f, k * k) * size, 11.f * size, kDanger, eye, 70.f, (i ? -260.f : 260.f) * k); }
	}
	for (const Bolt& l : bolts) { Forked(l, eye); }
	PowerBuild(eye, right, up, g);
	CraftBuild(eye, right, up, g);
	// Where a called mount waits when it cannot come closer.
	if (g.steed.marked && g.steed.Out() && !g.Riding()) { Circle(g.steed.goal + lift, flat, 110.f + 12.f * std::sin(clock * 3.f), 7.f, kGold, eye); Line(g.steed.goal, g.steed.goal + Vec3(0.f, 0.f, 700.f), 8.f, Fade(kGold, 0.35f), eye); }
	for (const Loop& l : loops) { const float k = l.age / l.life; Circle(l.c, Norm(l.n, flat), Lerp(l.r0, l.r1, 1.f - (1.f - k) * (1.f - k)), l.width * (1.f - 0.6f * k), Fade(l.tint, 1.f - k * k), eye, l.gap, l.turn * k); }

	for (const Trail& t : trails)
	{
		for (size_t i = 1; i < t.a.size() && quads[1].size() < kQuads[1] * 4; ++i)
		{
			// A fast blade moves far between two frames. A curve through its places keeps the edge round.
			const size_t w = i > 1 ? i - 2 : 0, z = std::min(i + 1, t.a.size() - 1);
			const auto Curve = [&](const std::vector<Vec3>& p, float k)
			{
				const Vec3 &p0 = p[w], &p1 = p[i - 1], &p2 = p[i], &p3 = p[z];
				return (p1 * 2.f + (p2 - p0) * k + (p0 * 2.f - p1 * 5.f + p2 * 4.f - p3) * (k * k) + (p1 * 3.f - p0 - p2 * 3.f + p3) * (k * k * k)) * 0.5f;
			};
			const auto Shade = [&](float k) { const float s = Clamp01(1.f - Lerp(t.age[i - 1], t.age[i], k) / t.linger); return Fade(t.tint, s * s * 0.42f); };
			const int steps = std::clamp(static_cast<int>(Dist(t.b[i - 1], t.b[i]) / 14.f), 1, 6);
			for (int n = 0; n < steps && quads[1].size() < kQuads[1] * 4; ++n)
			{
				const float k0 = static_cast<float>(n) / static_cast<float>(steps), k1 = static_cast<float>(n + 1) / static_cast<float>(steps);
				const Tint c0 = Shade(k0), c1 = Shade(k1);
				quads[1].push_back({Curve(t.a, k0), {0.f, 0.f}, c0}); quads[1].push_back({Curve(t.b, k0), {0.f, 0.5f}, c0}); quads[1].push_back({Curve(t.b, k1), {1.f, 0.5f}, c1}); quads[1].push_back({Curve(t.a, k1), {1.f, 0.f}, c1});
			}
		}
	}
	for (const Mote& m : motes)
	{
		const float k = m.age / m.life;
		if (m.sheet == Sheet::Streak) { Line(m.p - m.v * m.stretch, m.p, m.size * (1.f - 0.6f * k), Fade(m.c, 1.f - k), eye); }
		else if (m.flap > 0.f) { const float beat = std::sin(m.age * m.flap * 2.f * kPi); Dot3(m.sheet, m.p, m.size, Fade(m.c, std::min(1.f, (1.f - k) * 3.f) * std::min(k * 12.f, 1.f)), right * (0.75f + 0.45f * beat), up * (0.42f - 0.2f * beat)); }
		else { Dot3(m.sheet, m.p, m.size, Fade(m.c, m.sheet == Sheet::Smoke ? (1.f - k) * std::min(k * 6.f, 1.f) : 1.f - k), right, up); }
	}

	// Lights that somebody carries, far away in the dark.
	for (const Vec3& p : g.glims) { const float d = Dist(p, eye), k = 1.f + 0.12f * std::sin(clock * 11.f + p.x) + 0.08f * std::sin(clock * 23.f + p.y); if (d > 1500.f) { Dot3(Sheet::Glow, p, (14.f + d * 0.0022f) * k, Fade({6.f, 2.9f, 0.9f, 0.9f}, Clamp01((d - 1500.f) / 1500.f)), right, up); } }
	Marks(eye, g);

	// Things worth walking towards.
	if (g.scout.exitT > 0.f) { Line(g.scout.base, g.scout.top, 5.f, Fade(kEcho, 0.5f * Clamp01(g.scout.exitT)), eye); }
	for (const Vec3& p : g.prints) { if (Dist(p, eye) < 12000.f) { Circle(p + lift, flat, 13.f, 4.f, {1.0f, 2.4f, 2.6f, 0.8f}, eye); } }
	for (const Vec3& a : g.stride.anchors) { if (Dist(a, eye) < 5000.f && g.book.Has(Ability::SkyHook)) { Dot3(Sheet::Glow, a, 46.f + 8.f * std::sin(clock * 3.f), kGold, right, up); } }
	const auto flags = [&](const std::vector<Vec3>& course, size_t mark)
	{
		for (size_t i = mark; i < course.size() && i < mark + 2; ++i) { const Tint c = i == mark ? kGold : Fade(kGold, 0.3f); Circle(course[i] + Vec3(0.f, 0.f, 150.f), Norm(Flat(eye - course[i]), {1.f, 0.f, 0.f}), 150.f, 8.f, c, eye, 40.f, clock * 60.f); Line(course[i], course[i] + Vec3(0.f, 0.f, 1600.f), 10.f, Fade(c, 0.35f), eye); }
	};
	flags(g.trial.course, g.trial.mark);
	flags(g.quests.course, g.quests.mark);
	for (size_t i = 0; i < g.world->things.size(); ++i)
	{
		const Thing& t = g.world->things[i];
		if (std::fabs(t.pos.x - eye.x) > 5000.f || std::fabs(t.pos.y - eye.y) > 5000.f || !g.ThingShown(i)) { continue; }
		const float pulse = 0.7f + 0.3f * std::sin(clock * 2.4f + static_cast<float>(i));
		if (t.kind == ThingKind::HiddenShrine && !g.prog.hidden.count(t.id)) { Dot3(Sheet::Glow, t.pos + Vec3(0.f, 0.f, 70.f), 34.f * pulse, {0.8f, 2.6f, 2.8f, 0.7f}, right, up); }
		if (t.kind == ThingKind::Discovery && t.reach > 0.f && !g.prog.notes.count(t.id)) { Dot3(Sheet::Glow, t.pos + Vec3(0.f, 0.f, 60.f), 20.f * pulse, {2.8f, 2.2f, 1.1f, 0.8f}, right, up); }
		if (t.kind == ThingKind::Source)
		{
			// An element that still sleeps breathes in its own colour.
			for (int e = 0; e < kElements; ++e)
			{
				if (t.text != GetElement(static_cast<Element>(e)).id || g.prog.Has(static_cast<Element>(e))) { continue; }
				Tint c = ElementTint(static_cast<Element>(e));
				c.a = 0.8f;
				Dot3(Sheet::Glow, t.pos + Vec3(0.f, 0.f, e == 3 ? 300.f : 170.f), 70.f * pulse, c, right, up);
			}
		}
		if (t.kind == ThingKind::Supply) { Dot3(Sheet::Glow, t.pos + Vec3(0.f, 0.f, 45.f), 18.f * pulse, {0.6f, 2.2f, 0.9f, 0.7f}, right, up); }
		if (t.kind == ThingKind::Shrine) { Dot3(Sheet::Glow, t.pos + Vec3(0.f, 0.f, 120.f), 60.f * pulse, g.prog.shrines.count(t.id) ? Tint{2.8f, 1.7f, 0.6f, 0.5f} : Tint{0.6f, 1.6f, 1.8f, 0.4f}, right, up); }
	}
	for (const int i : g.revealed) { if (i >= 0 && static_cast<size_t>(i) < g.world->things.size()) { const Vec3 p = g.world->things[static_cast<size_t>(i)].pos; Line(p, p + Vec3(0.f, 0.f, 900.f), 7.f, Fade(kHeal, 0.5f), eye); } }

	// Weather lives in a box around the camera and wraps, so it costs the same everywhere.
	const Region r = World::RegionAt(g.stride.pos);
	const bool snow = r == Region::WhiteCrown, ash = r == Region::AshSteps, leaf = r == Region::Crownreach || r == Region::CedarVale;
	const bool delta = r == Region::ReedDelta, sand = r == Region::OchreExpanse, grit = r == Region::BasaltMarch;
	const bool petal = r == Region::OrchardOfNames, spray = r == Region::MirrorCoast, scrap = r == Region::StillwaterReach;
	const int n = static_cast<int>((snow ? 420.f : (ash || sand ? 260.f : (leaf || scrap ? 70.f : 110.f))) * density);
	const float box = snow ? 1800.f : 2600.f;
	const Vec3 drift = (snow ? Vec3(120.f, 160.f, -190.f) : (ash ? Vec3(40.f, 60.f, 70.f) : sand ? YawDir(g.WindYaw()) * 1300.f : (leaf || petal ? Vec3(60.f, 90.f, -70.f) : grit ? Vec3(30.f, 18.f, -26.f) : spray ? Vec3(110.f, -150.f, 26.f) : scrap ? Vec3(-26.f, 34.f, -38.f) : Vec3(20.f, 14.f, 10.f)))) + (sand ? Vec3() : g.wind * 0.6f);
	const Vec3 blow = YawDir(g.WindYaw());
	for (int i = 0; i < n; ++i)
	{
		const uint32_t k = static_cast<uint32_t>(i);
		const auto wrap = [&](float seed0, float move, float e) { const float v = seed0 * box + move * clock - e; return v - box * std::floor(v / box) - box * 0.5f + e; };
		Vec3 p(wrap(Hash(k * 3u + 1u), drift.x, eye.x), wrap(Hash(k * 3u + 2u), drift.y, eye.y), wrap(Hash(k * 3u + 3u), drift.z, eye.z));
		p += Vec3(std::sin(clock * 1.3f + static_cast<float>(i)), std::cos(clock * 1.1f + static_cast<float>(i) * 1.7f), 0.f) * 30.f;
		const float d = Dist(p, eye), fade = Clamp01((d - 60.f) / 200.f) * Clamp01((box * 0.5f - d) / 300.f);
		if (fade <= 0.f) { continue; }
		if (snow) { Dot3(Sheet::Smoke, p, 2.6f + 2.2f * Hash(k + 9u), {0.92f, 0.95f, 1.f, 0.85f * fade}, right, up); }
		else if (ash) { if (i % 3) { Dot3(Sheet::Smoke, p, 3.2f, {0.20f, 0.18f, 0.17f, 0.8f * fade}, right, up); } else { Dot3(Sheet::Glow, p, 3.f, {5.f, 1.6f, 0.4f, fade}, right, up); } }
		else if (leaf) { const float spin = clock * 2.f + static_cast<float>(i); Dot3(Sheet::Smoke, p, 5.f, r == Region::Crownreach ? Tint{0.62f, 0.16f, 0.06f, 0.95f * fade} : Tint{0.22f, 0.34f, 0.10f, 0.9f * fade}, right * std::cos(spin), up * (0.5f + 0.5f * std::sin(spin * 0.7f)) + right * (0.4f * std::sin(spin))); }
		else if (delta) { const float beat = std::sin(clock * 1.1f + static_cast<float>(i) * 2.3f); if (beat > 0.2f) { Dot3(Sheet::Glow, p, 3.4f, {1.9f, 2.2f, 0.5f, 0.8f * fade * beat}, right, up); } } // fireflies
		else if (sand) { const float force = Clamp01(g.WindForce()); if (force > 0.02f) { Line(p, p + blow * (90.f + 60.f * Hash(k + 5u)), 1.6f, {0.86f, 0.60f, 0.38f, 0.42f * fade * force}, eye); } } // sand runs with the wind, and only then
		else if (grit) { Dot3(Sheet::Smoke, p, 2.2f, {0.30f, 0.30f, 0.32f, 0.5f * fade}, right, up); }
		// Petals over the Orchard, spray with the sun in it on the Coast, and at Stillwater scraps of paper that turn as they come down.
		else if (petal) { const float spin = clock * 1.6f + static_cast<float>(i); Dot3(Sheet::Smoke, p, 3.6f, i % 4 ? Tint{0.95f, 0.88f, 0.84f, 0.9f * fade} : Tint{0.88f, 0.52f, 0.50f, 0.9f * fade}, right * std::cos(spin), up * (0.4f + 0.6f * std::sin(spin * 0.8f)) + right * (0.4f * std::sin(spin))); }
		else if (spray) { if (i % 5) { Dot3(Sheet::Smoke, p, 2.2f, {0.90f, 0.94f, 0.96f, 0.45f * fade}, right, up); } else { Dot3(Sheet::Glow, p, 2.f, {1.6f, 1.7f, 1.7f, 0.7f * fade * Clamp01(std::sin(clock * 3.f + static_cast<float>(i)))}, right, up); } }
		else if (scrap) { const float spin = clock * 1.2f + static_cast<float>(i) * 1.7f; Dot3(Sheet::Smoke, p, 5.5f, {0.86f, 0.82f, 0.72f, 0.95f * fade}, right * std::cos(spin), up * (0.35f + 0.65f * std::fabs(std::sin(spin * 0.6f)))); }
		else { Dot3(Sheet::Glow, p, 2.4f, {0.5f, 0.9f, 1.0f, 0.5f * fade}, right, up); }
	}
}
} // namespace ab
