// What a weapon of the catalogue adds to the air: the colour of its cut, what falls from it, its glow while the signature waits,
// the moment it goes off, and what it leaves on the ground. All of it comes from the accent in its sheet.
#include "ab/ArmSheet.h"
#include "ab/Fx.h"

namespace ab
{
namespace
{
Tint Lit(const Hue& h, float a = 1.f) { return {h.r, h.g, h.b, a}; }
Tint Dim(const Tint& t, float a) { return {t.r, t.g, t.b, t.a * a}; }
/** How each kind of thing falls. */
struct Falls { Tint c; Sheet sheet; float size, life, fall, drag, stretch, speed; };
const Falls& FallsOf(Shed s)
{
	static const Falls all[static_cast<int>(Shed::Count)] = {
		{{0.f, 0.f, 0.f, 0.f}, Sheet::Glow, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f},
		{{9.f, 5.2f, 1.9f, 1.f}, Sheet::Streak, 1.6f, 0.30f, 900.f, 2.4f, 0.03f, 520.f},          // sparks
		{{7.f, 2.0f, 0.4f, 0.9f}, Sheet::Glow, 2.6f, 0.75f, -60.f, 1.4f, 0.f, 90.f},              // embers
		{{0.34f, 0.48f, 0.55f, 0.8f}, Sheet::Streak, 1.5f, 0.45f, 1000.f, 0.8f, 0.024f, 240.f},   // drops
		{{0.62f, 0.26f, 0.34f, 0.9f}, Sheet::Smoke, 3.4f, 1.30f, 46.f, 2.6f, 0.f, 130.f},         // petals
		{{0.24f, 0.34f, 0.10f, 0.9f}, Sheet::Smoke, 3.8f, 1.20f, 60.f, 2.4f, 0.f, 150.f},         // leaves
		{{0.86f, 0.92f, 0.98f, 0.55f}, Sheet::Smoke, 3.6f, 0.90f, 120.f, 2.2f, 0.f, 110.f},       // snow
		{{0.56f, 0.44f, 0.27f, 0.40f}, Sheet::Smoke, 9.f, 0.65f, 130.f, 3.f, 0.f, 150.f},         // sand
		{{0.03f, 0.03f, 0.05f, 0.75f}, Sheet::Smoke, 4.4f, 0.80f, 420.f, 2.f, 0.f, 140.f},        // ink
		{{3.6f, 4.2f, 4.8f, 0.9f}, Sheet::Glow, 2.2f, 0.45f, 30.f, 1.6f, 0.f, 70.f},              // glints
		{{0.30f, 0.30f, 0.31f, 0.34f}, Sheet::Smoke, 13.f, 1.00f, -30.f, 2.6f, 0.f, 70.f}};       // smoke
	return all[static_cast<int>(s) < static_cast<int>(Shed::Count) ? static_cast<int>(s) : 0];
}
} // namespace

void Effects::Falling(const Vec3& a, const Vec3& b, int n, int kind, float force)
{
	const Falls& f = FallsOf(static_cast<Shed>(kind));
	if (f.life <= 0.f) { return; }
	for (int i = 0; i < n && motes.size() < 1000; ++i)
	{
		Mote m;
		m.p = Mix(a, b, Rand()) + Ball() * 3.f; m.v = Ball() * (f.speed * force * Rand(0.2f, 1.f));
		m.life = f.life * Rand(0.6f, 1.2f); m.size = f.size * Rand(0.6f, 1.3f); m.fall = f.fall; m.drag = f.drag; m.stretch = f.stretch; m.c = f.c; m.sheet = f.sheet; m.drift = f.fall < 200.f ? 1.f : 0.f;
		motes.push_back(m);
	}
}

void Effects::ArmEvent(const Event& e, const Game& g)
{
	if (e.a < 0 || e.a >= kWeapons) { return; }
	const Accent& a = SheetOf(static_cast<Weapon>(e.a)).accent;
	const Vec3 up(0.f, 0.f, 1.f), at = e.pos.z > g.duel.hero.pos.z + 50.f ? e.pos : e.pos + up * 100.f;
	const Tint glow = Lit(a.glow);
	switch (static_cast<Beat>(e.b))
	{
	// Closing in while it waits, opening when it goes off, so that the two are never taken for each other.
	case Beat::Ready: Hoop(at, 74.f, 12.f, 0.34f, 4.f, glow, Norm(e.dir, up)); Rise(at - up * 70.f, 6, 24.f, glow); break;
	case Beat::Off:
		Hoop(at, 14.f, 150.f, 0.34f, 9.f, glow, up); Hoop(at, 8.f, 96.f, 0.26f, 5.f, Lit(a.trail), Norm(e.dir, up));
		Sparks(at, Norm(e.dir, up), softFlash ? 8 : 18, glow, 820.f, 5.f); Falling(at, at + up * 20.f, 16, static_cast<int>(a.shed), 2.f);
		break;
	case Beat::Faded: Rise(at - up * 70.f, 3, 20.f, Lit(a.glow, 0.35f)); break;
	case Beat::Crossed: Hoop(e.pos + up * 6.f, 16.f, 80.f, 0.3f, 5.f, glow, up); break;
	default: break;
	}
}

void Effects::ArmTick(const Game& g)
{
	// Twentyfold a second.
	const Hero& h = g.duel.hero;
	const Accent& a = SheetOf(h.Current()).accent;
	const Vec3 up(0.f, 0.f, 1.f);
	if (hot > 0.f && Rand() < 0.5f) { Mote m; m.p = Mix(edge[0], edge[1], Rand(0.2f, 1.f)); m.v = up * Rand(20.f, 70.f) + Ball() * 14.f; m.life = Rand(0.3f, 0.6f); m.size = Rand(1.4f, 3.f); m.drag = 0.8f; m.c = Lit(a.glow, 0.8f); motes.push_back(m); }
	for (const Trail& t : trails) { if (t.live && t.key == Cast::kHeroKey && !t.b.empty()) { Falling(Mix(t.a.back(), t.b.back(), 0.3f), t.b.back(), 3, static_cast<int>(a.shed), 1.f); } }
	for (const GroundMark& m : g.duel.marks)
	{
		const Accent& own = SheetOf(m.arm).accent;
		const Vec3 p = Mix(m.a, m.b, Rand()) + YawDir(Rand(0.f, 360.f)) * (m.wide * std::sqrt(Rand()));
		if (Rand() < 0.45f) { Falling(p + up * 4.f, p + up * 40.f, 1, static_cast<int>(own.shed), 0.4f); }
		if (Rand() < (m.shines ? 0.5f : 0.2f)) { Mote k; k.p = p + up * 4.f; k.v = up * Rand(30.f, 90.f); k.life = Rand(0.4f, 0.9f); k.size = Rand(1.5f, 3.f); k.drag = 0.7f; k.c = Lit(own.glow, 0.7f); motes.push_back(k); }
	}
}

void Effects::ArmDraw(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g)
{
	const Vec3 lift(0.f, 0.f, 6.f), flat(0.f, 0.f, 1.f);
	if (hot > 0.f)
	{
		// It breathes and never flashes.
		const Tint c = Lit(SheetOf(g.duel.hero.Current()).accent.glow, hot * (softFlash ? 0.30f : 0.42f) * (0.85f + 0.15f * std::sin(clock * 5.f)));
		Line(Mix(edge[0], edge[1], 0.12f), edge[1], 7.f, c, eye);
		Dot3(Sheet::Glow, edge[1], 9.f, Dim(c, 0.8f), right, up);
	}
	for (const GroundMark& m : g.duel.marks)
	{
		const Accent& a = SheetOf(m.arm).accent;
		const float k = Clamp01(m.life / 0.6f) * Clamp01((m.span - m.life) / 0.15f + 0.2f);
		const Tint c = Lit(a.glow, 0.55f * k);
		const Vec3 p = m.a + lift, q = m.b + lift;
		if (Dist2D(p, q) < 1.f)
		{
			Circle(p, flat, m.wide, 5.f, c, eye);
			Circle(p, flat, m.wide * (0.62f + 0.05f * std::sin(clock * 2.f)), 3.f, Dim(c, 0.5f), eye, 50.f, clock * 24.f);
			if (a.shed != Shed::None) { const Tint& body = FallsOf(a.shed).c; for (int i = 0; i < 5; ++i) { Dot3(Sheet::Smoke, p + YawDir(72.f * static_cast<float>(i) + 17.f * static_cast<float>(m.id)) * (m.wide * 0.45f), m.wide * 0.46f, {std::min(body.r, 1.f), std::min(body.g, 1.f), std::min(body.b, 1.f), 0.20f * k}, Vec3(0.f, 1.f, 0.f), Vec3(1.f, 0.f, 0.f)); } }
			if (m.shines) { Dot3(Sheet::Glow, p + flat * 26.f, 22.f + 3.f * std::sin(clock * 3.f), Lit(a.glow, k), right, up); Line(p, p + flat * 150.f, 5.f, Dim(c, 0.6f), eye); }
			continue;
		}
		const Vec3 side = Norm(Cross(flat, q - p)) * std::min(m.wide, 40.f);
		Line(p, q, 6.f, Lit(a.glow, 0.8f * k), eye);
		Line(p + side, q + side, 2.5f, Dim(c, 0.5f), eye); Line(p - side, q - side, 2.5f, Dim(c, 0.5f), eye);
	}
}
} // namespace ab
