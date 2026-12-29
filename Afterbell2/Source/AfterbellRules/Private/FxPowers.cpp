// What the elements look like: casts, the things they leave behind, and the places that answer them.
#include "ab/Fx.h"

namespace ab
{
Tint ElementTint(Element e)
{
	switch (e)
	{
	case Element::Lightning: return {3.2f, 5.2f, 9.f, 1.f};
	case Element::Fire: return {7.f, 2.2f, 0.45f, 1.f};
	case Element::Frost: return {2.2f, 4.2f, 5.6f, 1.f};
	case Element::Wind: return {1.6f, 2.8f, 2.2f, 1.f};
	case Element::Water: return {0.7f, 2.6f, 4.6f, 1.f};
	case Element::Stone: return {4.2f, 3.0f, 1.5f, 1.f};
	case Element::Wood: return {1.7f, 4.4f, 1.2f, 1.f};
	default: return {6.f, 5.4f, 3.8f, 1.f};
	}
}

namespace
{
constexpr Tint kGrit{0.40f, 0.36f, 0.31f, 0.42f}, kMist{0.62f, 0.74f, 0.80f, 0.34f}, kSmoke{0.11f, 0.095f, 0.09f, 0.45f}, kFlame{7.f, 2.2f, 0.45f, 0.9f};
Tint Dim(const Tint& t, float a) { return {t.r, t.g, t.b, t.a * a}; }
} // namespace

/** Water thrown low and forward: drops, and the mist above them. */
void Effects::Spill(const Vec3& at, float yaw, float half, float reach, int n)
{
	for (int i = 0; i < n && motes.size() < 1100; ++i)
	{
		Mote m;
		const Vec3 d = YawDir(yaw + Rand(-half, half));
		m.life = Rand(0.35f, 0.8f); m.drag = 1.8f; m.p = at + d * Rand(0.f, 60.f) + Vec3(0.f, 0.f, Rand(4.f, 30.f));
		m.v = d * (reach * Rand(0.5f, 1.f) * 1.8f / (1.f - std::exp(-1.8f * m.life))) + Vec3(0.f, 0.f, Rand(60.f, 260.f)); m.fall = 760.f;
		if (i % 4 == 0) { m.sheet = Sheet::Smoke; m.size = Rand(14.f, 30.f); m.grow = 70.f; m.c = kMist; m.fall = 40.f; }
		else { m.sheet = Sheet::Streak; m.size = Rand(1.4f, 3.4f); m.stretch = 0.03f; m.c = {0.5f, 1.1f, 1.5f, 0.8f}; }
		motes.push_back(m);
	}
}

void Effects::Flames(const Vec3& at, int n, float radius, float tall)
{
	for (int i = 0; i < n && motes.size() < 1050; ++i)
	{
		Mote m;
		m.p = at + YawDir(Rand(0.f, 360.f)) * (radius * std::sqrt(Rand())); m.v = Vec3(Rand(-20.f, 20.f), Rand(-20.f, 20.f), tall * Rand(1.1f, 2.2f));
		m.life = Rand(0.3f, 0.6f); m.drag = 0.8f; m.grow = -9.f; m.size = Rand(8.f, 19.f); const float h = Rand(); m.c = {7.f, 1.5f + 1.8f * h, 0.25f + 0.4f * h, 0.75f};
		if (i % 6 == 5) { m.sheet = Sheet::Smoke; m.c = kSmoke; m.size = 16.f; m.grow = 50.f; m.life *= 2.2f; }
		motes.push_back(m);
	}
}

void Effects::PowerEvent(const Event& e, const Game& g)
{
	const Vec3 up(0.f, 0.f, 1.f), feet(e.pos.x, e.pos.y, g.stride.pos.z + 8.f);
	const auto Glow = [&](const Vec3& at, float size, float life, const Tint& t) { if (softFlash || motes.size() > 1100) { return; } Mote m; m.p = at; m.life = life; m.size = size; m.c = t; motes.push_back(m); };
	switch (e.type)
	{
	case Ev::Cast:
	{
		const Element el = static_cast<Element>(e.a);
		const float yaw = DirYaw(e.dir);
		if (el == Element::Water) { Spill(feet, yaw, 48.f, 620.f, 90); }
		else if (el == Element::Stone) { Puff(feet, 6, 30.f, kGrit, 200.f); Hoop(feet, 20.f, 150.f, 0.3f, 9.f, ElementTint(el)); }
		else if (el == Element::Wood) { Rise(feet, 14, 60.f, ElementTint(el)); Sparks(e.pos, e.dir, 10, ElementTint(el), 420.f, 3.f); }
		else if (el == Element::Light)
		{
			Hoop(e.pos, 30.f, 640.f, 0.6f, 22.f, ElementTint(el), up); Hoop(feet, 60.f, 1300.f, 0.95f, 14.f, Dim(ElementTint(el), 0.55f), up);
			Rise(feet, 40, 160.f, ElementTint(el)); Glow(e.pos + up * 40.f, 150.f, 0.22f, {5.f, 4.6f, 3.4f, 1.f});
		}
		break;
	}
	case Ev::Raise:
	{
		const Vec3 side(-e.dir.y, e.dir.x, 0.f);
		for (int i = -2; i <= 2; ++i)
		{
			const Vec3 p = e.pos + side * (e.v * 0.22f * static_cast<float>(i));
			if (e.b == 2) { Rise(p, 6, 40.f, ElementTint(Element::Wood)); Puff(p, 1, 16.f, kGrit, 90.f); }
			else { Puff(p + up * 10.f, 4, 30.f, e.b == 1 ? kMist : kGrit, 240.f); Sparks(p + up * 20.f, up, 6, e.b == 1 ? ElementTint(Element::Frost) : Tint{3.f, 2.4f, 1.6f, 1.f}, 620.f, 4.f); }
		}
		break;
	}
	case Ev::Bound:
		if (threads.size() < 12) { threads.push_back({e.pos, e.pos + e.dir, 0.f, e.a >= 0 ? 0.45f : 0.7f}); }
		Sparks(e.pos + e.dir, -Norm(e.dir), 12, ElementTint(Element::Wood), 420.f, 3.f);
		if (e.a >= 0) { Hoop(e.pos + e.dir, 90.f, 34.f, 0.3f, 6.f, e.b ? Tint{6.f, 3.4f, 0.9f, 1.f} : ElementTint(Element::Wood), up); }
		break;
	case Ev::Snap:
		if (e.b == 1) { Flames(e.pos - up * 60.f, 18, 60.f, 160.f); }
		Sparks(e.pos, up, e.b == 0 ? 8 : 20, e.b == 1 ? kFlame : ElementTint(Element::Wood), 520.f, 3.5f);
		break;
	case Ev::Thaw:
		if (e.b == 2) { Puff(e.pos + up * 8.f, 2, 34.f, kMist, 90.f); Rise(e.pos, 3, 110.f, ElementTint(Element::Frost)); }
		else if (e.b == 0) { Sparks(e.pos + up * 6.f, up, 7, ElementTint(Element::Frost), 330.f, 3.f); }
		else { Puff(e.pos + up * 6.f, 4, 40.f, {0.55f, 0.66f, 0.70f, 0.4f}, 190.f); Hoop(e.pos + up * 2.f, 30.f, 190.f, 0.8f, 5.f, {0.5f, 0.8f, 0.9f, 0.6f}); }
		break;
	case Ev::Worked:
	{
		if (e.b == 2) { Puff(e.pos + up * 20.f, 16, 50.f, kGrit, 230.f); break; }
		const MarkKind k = static_cast<MarkKind>(e.a);
		static constexpr Element by[kMarkKinds] = {Element::Fire, Element::Fire, Element::Lightning, Element::Frost, Element::Wind, Element::Water, Element::Stone, Element::Stone, Element::Wood, Element::Light};
		const Tint t = ElementTint(by[std::clamp(e.a, 0, kMarkKinds - 1)]);
		if (e.b == 3) { Puff(e.pos, 3, 20.f, k == MarkKind::Brazier ? kSmoke : kMist, 80.f); break; }
		if (e.tag == std::string_view("out")) { Hoop(e.pos, 20.f, 150.f, 0.55f, 7.f, ElementTint(Element::Water)); Spill(e.pos, 0.f, 180.f, 200.f, 30); Puff(e.pos, 14, 40.f, kSmoke, 210.f); break; }
		Hoop(e.pos, 20.f, 190.f, 0.55f, 9.f, t, k == MarkKind::Mill || k == MarkKind::Lens ? e.dir : up);
		if (k == MarkKind::Brazier) { Flames(e.pos, 26, 34.f, 190.f); }
		else if (k == MarkKind::Vines) { Flames(e.pos - up * 120.f, 40, 120.f, 240.f); }
		else if (k == MarkKind::Mill) { Fan(e.pos - e.dir * 500.f, DirYaw(e.dir), 20.f, 700.f, Element::Wind); }
		else if (k == MarkKind::Slab) { Puff(e.pos, 22, 80.f, kGrit, 420.f); Sparks(e.pos, -e.dir, 40, {3.f, 2.4f, 1.6f, 1.f}, 900.f, 7.f); }
		else if (k == MarkKind::Raft) { Spill(e.pos, 0.f, 180.f, 330.f, 50); }
		else { Rise(e.pos - up * 60.f, 24, 60.f, t); Sparks(e.pos, up, 20, t, 620.f, 4.f); }
		break;
	}
	default: break;
	}
}

/** Things that keep burning, dripping or glowing. Twenty times a second. */
void Effects::PowerDrip(const Game& g)
{
	const Hero& h = g.duel.hero;
	const Vec3 up(0.f, 0.f, 1.f);
	for (const Prop& p : g.duel.props)
	{
		if (!p.alive || p.life <= 0.f) { continue; }
		if (p.kind == PropKind::Embers) { Flames(p.pos, Rand() < 0.7f ? 2 : 1, 80.f, 90.f); }
		else if (p.kind == PropKind::Hedge && !p.open) { Flames(p.pos + YawRight(p.yaw) * Rand(-p.radius, p.radius) + up * 30.f, 3, 40.f, 120.f); }
		else if (p.kind == PropKind::Whirl && p.order == 0) { Spill(p.pos + YawDir(Rand(0.f, 360.f)) * (p.radius * 0.7f), Rand(0.f, 360.f), 60.f, 120.f, 2); }
		else if (p.kind == PropKind::Whirl) { Puff(p.pos + YawDir(clock * 400.f) * (p.radius * 0.5f) + up * 40.f, 1, 26.f, {0.6f, 0.64f, 0.62f, 0.18f}, 120.f); }
		else if (p.kind == PropKind::Fissure && p.open) { Puff(p.home + up * 6.f, 2, 24.f, kGrit, 190.f); Sparks(p.home + up * 8.f, up, 3, ElementTint(Element::Stone), 380.f, 4.f); }
		else if (p.kind == PropKind::Surge) { const float r = std::min(900.f * p.t, p.radius), half = p.order ? 78.f : 48.f; if (r < p.radius - 5.f) { for (int i = 0; i < 5; ++i) { const float a = p.yaw + Rand(-half, half); Spill(p.pos + YawDir(a) * r, a, 20.f, 90.f, 2); } } }
	}
	for (const Fighter& f : g.duel.foes)
	{
		if (!f.Alive()) { continue; }
		if (f.oil > 0.f && Rand() < 0.3f) { Puff(f.pos + up * 12.f, 1, 14.f, {0.05f, 0.04f, 0.035f, 0.6f}, 30.f); }
		if (f.wet > 0.f && Rand() < 0.35f && motes.size() < 1000) { Mote m; m.p = f.pos + YawDir(Rand(0.f, 360.f)) * f.radius + up * (f.height * Rand(0.3f, 0.8f)); m.life = 0.4f; m.size = 1.6f; m.fall = 800.f; m.stretch = 0.03f; m.v = Vec3(0.f, 0.f, -40.f); m.c = {0.5f, 0.9f, 1.1f, 0.8f}; m.sheet = Sheet::Streak; motes.push_back(m); }
	}
	if (h.glow > 0.f) { Rise(h.pos, 1, 50.f, ElementTint(Element::Light)); }
	for (size_t i = 0; i < g.world->marks.size(); ++i)
	{
		const WorkMark& m = g.world->marks[i];
		const MarkRun::State& s = g.marks.marks[i];
		if (Dist2D(m.pos, h.pos) > 5000.f) { continue; }
		if (m.kind == MarkKind::Brazier && s.on == (m.element == Element::Fire)) { Flames(m.Heart(), 1, 22.f * m.size, 110.f); }
		if (m.kind == MarkKind::Vines && s.on && s.t < 1.7f) { Flames(m.pos + YawRight(m.yaw) * Rand(-150.f, 150.f) + up * (300.f * Clamp01(s.t / 1.6f)), 6, 40.f, 180.f); }
		if (m.kind == MarkKind::Raft && s.on && s.held < 1.0e6f) { Spill(g.RaftPos(i), m.yaw, 170.f, 160.f, 3); }
	}
}

void Effects::PowerBuild(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g)
{
	const Vec3 flat(0.f, 0.f, 1.f), lift(0.f, 0.f, 7.f);
	const Tint green = ElementTint(Element::Wood);
	const auto Arc = [&](const Vec3& c, float yaw, float half, float r, float width, const Tint& t)
	{
		const int n = std::clamp(static_cast<int>(half * r / 1700.f), 6, 24);
		for (int i = 0; i < n; ++i) { const float a0 = yaw - half + 2.f * half * static_cast<float>(i) / static_cast<float>(n), a1 = yaw - half + 2.f * half * static_cast<float>(i + 1) / static_cast<float>(n); Line(c + YawDir(a0) * r, c + YawDir(a1) * r, width, t, eye); }
	};
	for (const Prop& p : g.duel.props)
	{
		if (!p.alive || p.life <= 0.f) { continue; }
		if (p.kind == PropKind::Whirl)
		{
			const bool gale = p.order == 1;
			const Tint t = gale ? ElementTint(Element::Wind) : Tint{0.9f, 2.4f, 3.4f, 1.f};
			const float k = std::min(Clamp01(p.t / 0.3f), Clamp01(p.life / 0.5f));
			for (int i = 0; i < 4; ++i)
			{
				const float u = std::fmod(clock * 0.45f + 0.25f * static_cast<float>(i), 1.f), r = p.radius * (1.f - 0.86f * u);
				Circle(p.pos + lift + flat * (gale ? 260.f * u : 0.f), flat, r, 7.f, Dim(t, 0.7f * k * std::min(u * 5.f, 1.f)), eye, 150.f, clock * (gale ? -420.f : -260.f) - 70.f * static_cast<float>(i));
			}
		}
		else if (p.kind == PropKind::Surge)
		{
			const float r = std::min(900.f * p.t, p.radius), half = p.order ? 80.f : 50.f, k = r < p.radius ? 1.f : Clamp01(p.life / 0.4f);
			Arc(p.pos + lift * 3.f, p.yaw, half, r, 15.f, {0.8f, 2.4f, 3.6f, 0.8f * k}); Arc(p.pos + lift, p.yaw, half, r * 0.86f, 9.f, {0.4f, 1.3f, 2.0f, 0.5f * k});
		}
		else if (p.kind == PropKind::Fissure)
		{
			const Vec3 dir = Norm(Flat(p.home - p.pos)), side(-dir.y, dir.x, 0.f);
			const float len = Dist2D(p.home, p.pos), k = Clamp01(p.life / 0.8f);
			Vec3 last = p.pos + lift * 0.6f;
			for (float s = 45.f; s < len; s += 45.f)
			{
				const float j = (std::fmod(std::fabs(std::sin(s * 12.9898f + p.pos.x)) * 43758.5f, 1.f) - 0.5f) * 44.f;
				Vec3 q = p.pos + dir * s + side * j;
				q.z = Lerp(p.pos.z, p.home.z, s / std::max(len, 1.f)) + 4.f;
				Line(last, q, 5.5f, {5.f, 2.6f, 0.8f, k}, eye);
				last = q;
			}
		}
		else if (p.kind == PropKind::Rampart && p.order == 0 && p.t < 0.6f) { Line(p.pos - YawRight(p.yaw) * p.radius + lift, p.pos + YawRight(p.yaw) * p.radius + lift, 9.f, Dim(ElementTint(Element::Stone), 1.f - p.t / 0.6f), eye); }
	}
	// A bound foe wears the thread, tighter as it runs out.
	for (const Fighter& f : g.duel.foes)
	{
		if (!f.Alive() || f.bind <= 0.f) { continue; }
		for (int i = 0; i < 3; ++i) { Circle(f.pos + flat * (f.height * (0.25f + 0.22f * static_cast<float>(i))), Norm(flat + YawDir(120.f * static_cast<float>(i)) * 0.35f), f.radius * 1.15f, 3.f, Dim(green, std::min(1.f, 0.35f + f.bind * 0.4f)), eye, 30.f, clock * 50.f); }
	}
	for (const Thread& t : threads)
	{
		const float k = 1.f - t.age / t.life;
		const Vec3 dir = Norm(t.b - t.a), side = Norm(Cross(dir, flat), {0.f, 1.f, 0.f});
		Vec3 last = t.a;
		for (int i = 1; i <= 14; ++i) { const float u = static_cast<float>(i) / 14.f; const Vec3 q = Mix(t.a, t.b, u) + (side * std::sin(u * 13.f + t.age * 20.f) + flat * std::cos(u * 13.f + t.age * 20.f)) * (14.f * std::sin(u * kPi)); Line(last, q, 3.4f, Dim(green, k), eye); last = q; }
	}
	const Hero& h = g.duel.hero;
	if (h.glow > 0.f) { const float k = Clamp01(h.glow / 1.2f); Dot3(Sheet::Glow, h.pos + flat * 120.f, 150.f, {1.5f, 1.35f, 0.95f, 0.45f * k}, right, up); Circle(h.pos + lift, flat, 62.f, 4.f, Dim(ElementTint(Element::Light), 0.6f * k), eye); }

	for (size_t i = 0; i < g.world->marks.size(); ++i)
	{
		const WorkMark& m = g.world->marks[i];
		const MarkRun::State& s = g.marks.marks[i];
		if (std::fabs(m.pos.x - eye.x) > 6000.f || std::fabs(m.pos.y - eye.y) > 6000.f) { continue; }
		const Vec3 heart = m.Heart();
		const Tint t = ElementTint(m.element);
		const bool wanted = !m.field.empty() && m.field == g.trial.id;
		if (s.on)
		{
			if (m.kind == MarkKind::Switch)
			{
				const int beat = static_cast<int>(clock * 11.f);
				for (int k = 0; k < 3; ++k) { const float a = 97.f * static_cast<float>((beat + k * 5) % 23), b = a + 80.f; Line(heart + YawDir(a) * 40.f + flat * (18.f * std::sin(a)), heart + YawDir(b) * 40.f + flat * (18.f * std::cos(b)), 2.4f, Dim(t, 0.7f), eye); }
				Dot3(Sheet::Glow, heart, 46.f, Dim(t, 0.35f), right, up);
			}
			if (m.kind == MarkKind::Lens) { Dot3(Sheet::Glow, heart, 60.f, Dim(t, 0.7f), right, up); Line(heart, heart + YawDir(m.yaw) * 900.f - flat * 60.f, 16.f, Dim(t, 0.28f), eye); }
			// How long it will still wait for the others.
			if (wanted) { Circle(heart, Norm(eye - heart), 74.f, 4.f, t, eye, 360.f * Clamp01(s.t / kFieldHold), -90.f); }
			continue;
		}
		if (wanted) { Line(m.pos, m.pos + flat * 1100.f, 9.f, Dim(t, 0.4f), eye); Circle(heart, Norm(eye - heart), 74.f, 3.f, Dim(t, 0.6f), eye); }
		else if (m.field.empty() && g.prog.Has(m.element)) { Dot3(Sheet::Glow, heart, 24.f + 6.f * std::sin(clock * 2.1f + static_cast<float>(i)), Dim(t, 0.35f), right, up); }
	}
}
} // namespace ab
