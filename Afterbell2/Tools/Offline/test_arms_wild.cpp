// Every bow, gun and thrown weapon in the hands of somebody who presses everything at once. See test_signs.cpp for the same with blades.
#include "far.h"
#include <cmath>
#include <set>

using namespace ab;

namespace
{
/** Open water with a wall in the middle of it, a roof on one side and a trunk to stand behind on the other. */
struct Yonder : far::Shore
{
	Yonder()
	{
		boxes.push_back({{1300.f, -900.f, 0.f}, {1340.f, 900.f, 260.f}});
		boxes.push_back({{500.f, 150.f, 420.f}, {1290.f, 900.f, 450.f}});
		walls.push_back({{0.f, 130.f, 0.f}, 50.f});
	}
};

/** A minute of everything. Nothing breaks, nobody is stuck, a guardian stays a guardian, and the same buttons give the same fight. */
int Riot(Weapon w, uint32_t seed)
{
	const char* const name = GetArm(w).name;
	Vec3 last[2]; float left[2] = {};
	size_t most = 0; int offs = 0, loosed = 0;
	for (int again = 0; again < 2; ++again)
	{
		Yard y(w, 5u); StandIn world; world.any = true; Yonder land; y.d.things = &world; y.d.Bind(&y.book, &land); y.Learn(Ability::Rainfall);
		y.d.allies.push_back({}); y.d.allies.back().pos = {-300.f, 0.f, 0.f}; y.d.allies.back().hp = 1e6f;
		Rng r(seed);
		for (int round = 0; round < 4; ++round)
		{
			y.d.ClearFoes(7); y.d.hero.pos = {}; land.from = round % 2 ? 1e9f : 200.f;
			if (round == 3) { y.d.StartBoss(Boss::Bellkeeper, {700.f, 0.f, 0.f}, 180.f, {}, 1500.f, false); }
			else
			{
				for (const Foe k : round == 1 ? std::vector<Foe>{Foe::Veiled, Foe::Veiled, Foe::Chanter, Foe::Musketeer, Foe::Hound} : std::vector<Foe>{Foe::Watchman, Foe::Bulwark, Foe::Slinger, Foe::Halberdier, Foe::Hound}) { y.Put(k, r.R(300.f, 1200.f), r.R(-450.f, 450.f), round != 0, true, 700.f); }
				y.d.foes.front().errand = round == 0; y.d.foes.front().goal = {3000.f, 2000.f, 0.f};
				// In one of the three rounds they all come at him. In the others the swords stay where they are, or he would never get a shot off.
				if (round != 1) { for (Fighter& f : y.d.foes) { if (!f.errand) { f.pinned = 99.f; } } }
			}
			int phase = y.d.boss.phase, target = -1; float where = 0.f, sky = 42.f, rest = 0.5f;
			for (int t = 0; t < 900; ++t)
			{
				const float u = r.R(0.f, 1.f);
				if (t % 45 == 0) { target = y.d.foes.empty() ? -1 : t < 180 ? y.d.foes.front().id : y.d.foes[static_cast<size_t>(r.R(0.f, 0.999f) * static_cast<float>(y.d.foes.size()))].id; y.in.aim = r.R(0.f, 1.f) < 0.92f; where = r.R(0.f, 1.f); sky = r.R(25.f, 69.f); rest = r.R(0.f, 1.f) < 0.6f ? 0.5f : 0.04f; }
				const Fighter* f = y.d.Find(target);
				// At the man, at the ground before him, or into the sky over him.
				if (f) { if (where < 0.55f) { far::PointAt(y, target); } else { far::PointAt(y, f->pos + (where < 0.8f ? Norm(Flat(y.d.hero.pos - f->pos)) * r.R(0.f, 350.f) : Vec3())); } if (where >= 0.8f) { y.in.aimPitch = sky; } }
				// Mostly he waits until the string is back, and now and then he does not.
				{ const float go = r.R(0.f, 1.f); if (y.in.loose) { if (go < (y.d.hero.aim.pull >= 0.999f ? 0.5f : 0.012f)) { y.in.loose = false; } } else if (go < rest) { y.in.loose = true; } }
				y.in.reload = u > 0.05f && u < 0.053f; y.in.dodge = u > 0.40f && u < 0.405f; y.in.echo = u > 0.50f && u < 0.503f; y.in.swap = u > 0.60f && u < 0.6015f; y.in.ranged = u > 0.70f && u < 0.7015f; y.in.heal = u > 0.80f && u < 0.8015f; y.in.awaken = u > 0.81f && u < 0.8115f;
				if (u > 0.20f && u < 0.204f) { y.in.guard = y.in.guardHeld = true; } else if (u > 0.30f && u < 0.40f) { y.in.guardHeld = false; }
				if (t % 25 == 0) { y.in.move = r.R(0.f, 1.f) < 0.5f ? Vec3() : YawDir(r.R(0.f, 360.f)); y.in.crouched = r.R(0.f, 1.f) < 0.2f; y.in.covered = r.R(0.f, 1.f) < 0.3f; y.d.hero.wading = r.R(0.f, 1.f) < 0.3f; y.d.raining = t % 100 == 0; y.d.freezing = t % 75 == 0; }
				if (r.R(0.f, 1.f) < 0.01f) { y.Jump(); }
				for (int& n : y.d.bag.count) { n = std::max(n, 6); }
				y.d.hero.hp = std::max(y.d.hero.hp, 60.f);
				const Fighter* b = y.d.Find(y.d.boss.fighter); const float was = b ? b->hp : 0.f;
				if (!y.d.hero.drawn && t % 90 == 0) { y.in.ranged = true; }
				y.Tick();
				const Hero& h = y.d.hero;
				if (!std::isfinite(h.pos.x + h.pos.y + h.pos.z + h.hp + h.guard + h.yaw + h.vel.x + h.push.x) || h.pos.z < -1.f || h.pos.z > 1500.f) { CHECKM(false, "%s loses him at %d", name, t); break; }
				bool sane = true;
				for (const Shot& s : y.d.shots) { sane = sane && std::isfinite(s.pos.x + s.pos.y + s.pos.z + s.vel.x + s.vel.y + s.vel.z) && Len(s.vel) < 20000.f; }
				for (const Fighter& g : y.d.foes) { sane = sane && std::isfinite(g.pos.x + g.pos.y + g.pos.z + g.hp) && g.pos.z > -1.f; }
				if (!sane) { CHECKM(false, "%s sends something nowhere at %d", name, t); break; }
				most = std::max(most, y.d.marks.size());
				if (y.d.marks.size() > 24 || y.d.shots.size() > 80) { CHECKM(false, "%s litters: %zu marks, %zu in the air", name, y.d.marks.size(), y.d.shots.size()); break; }
				b = y.d.Find(y.d.boss.fighter);
				if (round == 3 && b)
				{
					if (y.d.boss.phase > phase + 1 || b->pinned > 0.f || b->dazed > 0.f || b->unarmed > 0.f || b->act == Act::Lifted || was - b->hp > b->maxHp * 0.34f) { CHECKM(false, "%s takes liberties with a guardian", name); break; }
					phase = y.d.boss.phase;
				}
			}
			offs += y.Offs(); loosed += far::Saw(y, Ev::Loose) + far::Saw(y, Ev::Report); y.log.clear();
			if (round == 3) { y.d.StandDown(); }
			y.d.ClearFoes(-1); y.in = HeroInput(); y.in.lock = -1; y.Run(4.f);
			CHECKM(y.d.hero.act == Act::Free, "%s leaves him in the middle of something (%d)", name, static_cast<int>(y.d.hero.act));
			CHECKM(y.d.shots.empty(), "%s leaves %zu in the air", name, y.d.shots.size());
		}
		last[again] = y.d.hero.pos; left[again] = y.d.hero.guard;
		y.d.things = nullptr;
	}
	std::printf("  %-18s %3d loosed, %3d times its art, at most %zu marks\n", name, loosed / 2, offs / 2, most);
	CHECKM(loosed > 20, "%s hardly shot: %d", name, loosed / 2);
	CHECKM(Dist(last[0], last[1]) < 0.001f && std::fabs(left[0] - left[1]) < 0.001f, "%s does not do the same thing twice", name);
	return offs;
}

/** The pincer ends a fight with a bow on his back as well as with a blade. */
void Closes(Weapon w)
{
	for (uint32_t seed = 1; seed <= 12; ++seed)
	{
		Yard y(w, seed); const int id = y.Put(Foe::Watchman, 300.f, 0.f, true, false, 20.f);
		y.Pincer(id);
		CHECKM(y.Down(id), "%s cannot end a fight with the pincer (%u)", GetArm(w).name, seed);
	}
}
/** Each lets go and lands with a sound of its own, and what its pages say fits on them. The trophies are made elsewhere. */
void Voices()
{
	std::set<std::string> known, gone, struck;
	const std::vector<Weapon> mine = OnShelf(Shelf::Ranged);
	int n = 0;
	for (const SoundDef& s : Sounds()) { known.insert(s.id); }
	for (int i = kBosses + 1; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		if (!IsRanged(w) || (CoreIndex(w) < 0 && std::find(mine.begin(), mine.end(), w) == mine.end())) { continue; }
		++n;
		const Accent& a = SheetOf(w).accent;
		char t[64]; std::snprintf(t, sizeof(t), "%s@%d", a.release.sound, static_cast<int>(std::lround(a.release.pitch * 20.f)));
		CHECKM(*a.release.sound && known.count(a.release.sound), "%s lets go with \"%s\"", GetArm(w).name, a.release.sound);
		CHECKM(gone.insert(t).second, "%s lets go like another: %s", GetArm(w).name, t);
		std::string blow;
		for (const SoundLayer& l : a.impact) { if (*l.sound) { std::snprintf(t, sizeof(t), "%s@%d ", l.sound, static_cast<int>(std::lround(l.pitch * 20.f))); blow += t; } }
		CHECKM(struck.insert(blow).second, "%s lands like another: %s", GetArm(w).name, blow.c_str());
	}
	CHECKM(n == 41, "%d ranged weapons instead of 41", n);
	for (const Weapon w : mine)
	{
		const WeaponDef& d = GetWeapon(w);
		for (const char* t : {d.trial, d.altFinisher, d.mods[0].name, d.mods[0].text, d.mods[1].name, d.mods[1].text}) { CHECKM(t && *t && std::string_view(t).size() < 78u, "%s: \"%s\"", GetArm(w).name, t ? t : ""); }
	}
}
} // namespace

int main()
{
	Voices();
	for (const Weapon w : OnShelf(Shelf::Ranged))
	{
		// Two minutes each, and up to six for those that ask for something rare.
		int offs = 0;
		for (uint32_t seed = 77u; seed < 83u && (seed < 79u || offs == 0); ++seed) { offs += Riot(w, seed); }
		CHECKM(offs > 0, "%s never went off in all that", GetArm(w).name);
		Closes(w);
	}
	return Done("arms_wild");
}
