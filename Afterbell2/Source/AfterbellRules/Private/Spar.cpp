#include "ab/Spar.h"
#include <cstdio>

namespace ab
{
namespace
{
/** Firm ground at about this height, with room to stand. */
bool Stands(const World& w, Vec3& at, float z)
{
	at.z = w.Ground({at.x, at.y, z + 90.f}, 180.f);
	return at.z > -1e8f && std::fabs(at.z - z) < 45.f && w.Free({at.x, at.y, at.z + 25.f}, 55.f, 150.f);
}
/** A level stretch: nobody can be pushed off it in the middle of a blow. */
bool Level(const World& w, const Vec3& at, const Vec3& way)
{
	for (int k = -6; k <= 14; ++k) { for (const float side : {-170.f, 0.f, 170.f}) { Vec3 q = at + way * (100.f * static_cast<float>(k)) + Vec3(-way.y, way.x, 0.f) * side; if (!Stands(w, q, at.z)) { return false; } } }
	return true;
}
/** Beside him, in front if there is room. */
Vec3 Beside(const Game& g)
{
	for (const float gap : {420.f, 300.f, 200.f}) { for (const float turn : {0.f, 35.f, -35.f, 75.f, -75.f, 130.f, -130.f, 180.f}) { Vec3 q = g.stride.pos + YawDir(g.stride.yaw + turn) * gap; if (Stands(*g.world, q, g.stride.pos.z)) { return q + Vec3(0.f, 0.f, 5.f); } } }
	return g.stride.pos + YawDir(g.stride.yaw) * 200.f + Vec3(0.f, 0.f, 20.f);
}
} // namespace

bool Spar::Begin(Game& g)
{
	begun = true;
	if (!street || !g.world || Level(*g.world, g.stride.pos, YawDir(g.stride.yaw))) { return false; }
	const Vec3* best = nullptr; Vec3 on; float yaw = 0.f, near_ = 1e9f;
	for (const std::vector<Vec3>& line : g.world->roads)
	{
		for (size_t i = 0; i + 1 < line.size(); ++i)
		{
			const float far = Dist2D(line[i], g.stride.pos);
			if (far > near_) { continue; }
			const Vec3 along = Norm(Flat(line[i + 1] - line[i])), at = OnLand(line[i].x / kM, line[i].y / kM);
			if (Level(*g.world, at, along)) { best = &line[i]; on = at; yaw = DirYaw(along); near_ = far; }
		}
	}
	if (!best) { return false; }
	g.travelTo = on; g.travelYaw = yaw; g.travelling = true;
	return true;
}

void Spar::Before(Game& g, Pad& pad, float dt)
{
	if (g.phase != Phase::Play || dt <= 0.f || foes.empty() || g.travelling) { return; }
	if (!begun && Begin(g)) { return; }
	Fighter* f = foe >= 0 ? g.duel.Find(foe) : nullptr;
	// Over the edge of a roof, behind a wall or out of sight: he is put in front of Ren again, as he is.
	lost = f && f->Alive() && (std::fabs(f->pos.z - g.stride.pos.z) > 220.f || Dist2D(f->pos, g.stride.pos) > 1300.f) ? lost + dt : 0.f;
	if (lost > 0.8f)
	{
		lost = 0.f; ++fetched; due = -1.f; waiting = open = false; swing = -1.f;
		f->pos = Beside(g); f->vel = f->push = {}; f->act = Act::Free; f->t = f->hold = 0.f; f->yaw = DirYaw(g.stride.pos - f->pos); f->aware = true;
	}
	if (!f || !f->Alive())
	{
		calm += dt; due = -1.f; waiting = false;
		if (calm < 1.6f) { return; }
		calm = 0.f;
		const Vec3 on = Beside(g);
		foe = g.duel.AddFoe(foes[next % foes.size()], on, DirYaw(g.stride.pos - on), kGroup);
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
