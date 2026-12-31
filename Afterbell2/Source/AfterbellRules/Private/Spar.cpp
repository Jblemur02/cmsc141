#include "ab/Spar.h"
#include <cstdio>

namespace ab
{
void Spar::Before(Game& g, Pad& pad, float dt)
{
	if (g.phase != Phase::Play || dt <= 0.f || foes.empty()) { return; }
	Fighter* f = foe >= 0 ? g.duel.Find(foe) : nullptr;
	if (!f || !f->Alive())
	{
		calm += dt; due = -1.f; waiting = false;
		if (calm < 1.6f) { return; }
		calm = 0.f;
		const Vec3 ahead = YawDir(g.stride.yaw);
		foe = g.duel.AddFoe(foes[next % foes.size()], g.stride.pos + ahead * 420.f + Vec3(0.f, 0.f, 20.f), g.stride.yaw + 180.f, kGroup);
		++next;
		f = g.duel.Find(foe);
		if (!f) { return; }
		f->aware = true;
		g.lock.id = foe;
	}
	g.duel.hero.hp = g.duel.hero.MaxHp(g.book);
	if (!hands) { return; }

	const float gap = Dist2D(f->pos, g.stride.pos) - f->radius;
	const Vec3 to = Norm(Flat(f->pos - g.stride.pos), YawDir(g.stride.yaw));
	if (g.lock.id != foe) { g.lock.id = foe; }
	hold -= dt; answer -= dt;
	if (due >= 0.f || waiting) { due -= dt; }
	if (swing >= 0.f && due <= swing) { pad.light = true; swing = -1.f; }
	if (waiting && due <= late)
	{
		waiting = false;
		if (red || way == Way::Dodge) { pad.dodge = true; pad.move = YawDir(DirYaw(to) + 90.f); }
		else { hold = 0.16f; }
	}
	pad.guard = pad.guard || hold > 0.f;
	if (answer <= 0.f && answer > -dt * 1.5f) { pad.light = true; }
	if (!waiting && hold <= 0.f && gap > 190.f && f->act != Act::Attack) { pad.move = to; }
}

void Spar::After(const Game& g)
{
	const auto Now = [&]() -> Tally& { return tally[static_cast<int>(way)]; };
	const Fighter* f = g.duel.Find(foe);
	if (open && due > 0.f && (!f || f->act != Act::Attack)) { ++Now().cut; open = waiting = false; swing = -1.f; }
	for (const Event& e : g.events)
	{
		switch (e.type)
		{
		case Ev::Glint:
			if (e.a != foe || waiting || !hands) { break; }
			// Each time another way, so that all of them come up against every blow.
			way = static_cast<Way>(asked % static_cast<int>(Way::Count)); ++asked;
			red = e.b == 1; due = e.v; waiting = open = true;
			late = way == Way::Late ? -0.045f : 0.06f;
			swing = way == Way::MidSwing && !red ? 0.20f : -1.f;
			if (red) { way = Way::Dodge; }
			++Now().tried;
			break;
		case Ev::Parry: ++Now().parried; answer = 0.12f; open = false; break;
		// A shield that stops Ren's own stroke is told in the same way, but further from him.
		case Ev::Block: if (Dist2D(e.pos, g.duel.hero.pos) < 20.f) { ++Now().blocked; open = false; } break;
		case Ev::Dodged: ++Now().dodged; open = false; break;
		case Ev::PerfectDodge: ++Now().perfect; open = false; break;
		case Ev::HeroHit: ++Now().hit; open = false; break;
		case Ev::Riposte: ++ripostes; break;
		case Ev::Kill: ++kills; break;
		default: break;
		}
	}
}

std::string Spar::Report() const
{
	static const char* names[] = {"standing", "in a swing", "45 ms late", "dodge"};
	std::string s;
	for (int i = 0; i < static_cast<int>(Way::Count); ++i)
	{
		const Tally& t = tally[i]; char line[160];
		std::snprintf(line, sizeof line, "%s: %d flashes, %d parried, %d blocked, %d dodged (%d perfect), %d hit, %d cut short; ", names[i], t.tried, t.parried, t.blocked, t.dodged, t.perfect, t.hit, t.cut);
		s += line;
	}
	char line[64]; std::snprintf(line, sizeof line, "%d ripostes, %d kills", ripostes, kills);
	return s + line;
}
} // namespace ab
