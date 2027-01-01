#pragma once
// One group of the living roads and Ren on its way, for every test that needs company.
#include "rig.h"
using namespace ab;

inline double D(float v) { return static_cast<double>(v); }
/** A new game in which only the roads are alive. The long rides keep the fixed encounters. */
inline void Begin(Rig& r, bool fixed = false) { r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; r.d.invincible = true; if (!fixed) { for (const Encounter& e : r.world.encounters) { r.g.prog.cleared.insert(e.id); } } }
/** The regions that are more than a name on the map. */
inline std::vector<int> Lands(const World& w) { std::vector<int> v; for (int k = 0; k < kRegions; ++k) { if (Traffic::Settled(w, static_cast<Region>(k))) { v.push_back(k); } } return v; }
inline Party& P(Rig& r, int i) { return r.g.roads.parties[static_cast<size_t>(i)]; }
/** A moment at which hostile groups may turn up. */
inline void Busy(Rig& r) { while (r.g.CalmRide()) { r.g.prog.seconds += 10.0; } r.g.quiet = 0.f; }
/** Everybody else has gone home for the night. */
inline void Alone(Rig& r, int keep) { for (size_t i = 0; i < r.g.roads.parties.size(); ++i) { if (static_cast<int>(i) != keep) { r.g.roads.parties[i].duty = Duty::Gone; } } }
inline int Men(const Rig& r, int party) { int n = 0; for (const Fighter& f : r.g.duel.foes) { n += f.encounter == kParties + party && f.Alive() ? 1 : 0; } return n; }
inline Vec3 Lead(const Rig& r, int party) { for (const Fighter& f : r.g.duel.foes) { if (f.encounter == kParties + party && f.Alive()) { return f.pos; } } for (const Passer& q : r.g.passers) { if (q.party == party) { return q.pos; } } return r.g.roads.parties[static_cast<size_t>(party)].pos; }

/** Finds a group of this kind and stands Ren on its way, `gap` ahead of it. Everybody else stays at home. */
inline int Bring(Rig& r, Band b, float gap = 15000.f, bool facing = true, int skip = 0, bool road = false)
{
	Traffic& t = r.g.roads;
	const bool event = b == Band::Ambush || b == Band::Caravan || b == Band::Traveller || b == Band::Wounded;
	const auto Good = [&](const Vec3& me, const Vec3& from)
	{
		bool good = Dist2D(me, from) > gap * 0.8f && !t.InRest(me, 3000.f) && !t.InRest(from, event ? 1000.f : 6000.f);
		for (const Outpost& o : r.world.outposts) { const float room = o.radius + (r.g.prog.freed.count(o.id) ? 4000.f : event ? 5200.f : 9500.f); good = good && Dist2D(o.pos, me) > room && Dist2D(o.pos, from) > room; }
		for (const Arena& a : r.world.arenas) { good = good && Dist2D(a.pos, me) > a.radius + 3000.f; }
		return good;
	};
	for (int pass = 0; pass < (event ? 1 : 2); ++pass)
	{
		for (size_t i = 0; i < t.parties.size(); ++i)
		{
			Party& p = t.parties[i];
			if (pass == 0 ? !p.on || p.duty == Duty::Gone || p.band != b : p.band == Band::Relief || p.camp < 0 || p.extra || p.band == Band::Merchant) { continue; }
			if (pass == 1) { t.Recall(i, GetBand(b).id, "", t.night); }
			if (p.lane < 0 || (road && t.lanes[static_cast<size_t>(p.lane)].ridge)) { continue; }
			const bool loop = t.lanes[static_cast<size_t>(p.lane)].loop, still = p.duty == Duty::Halt;
			const float len = t.Length(p);
			for (float s = 500.f; s < len; s += 1500.f)
			{
				for (const int way : {1, -1})
				{
					const float there = s + static_cast<float>(way) * gap;
					if (still && (way < 0 || s > 500.f)) { continue; }
					if (!loop && !still && (there < 0.f || there > len || s + static_cast<float>(way) * 4000.f < 0.f)) { continue; }
					const Vec3 from = still ? p.pos : t.Spot(p, s);
					Vec3 me = loop || still ? from + YawDir(40.f) * gap : t.Spot(p, there);
					if (loop || still)
					{
						bool ok = false;
						for (int k = 0; k < 24 && !ok; ++k) { me = from + YawDir(15.f * static_cast<float>(k)) * gap; me.z = r.world.MeshHeight(me.x, me.y); Vec3 on = me + Norm(Flat(from - me)) * 2800.f; on.z = r.world.MeshHeight(on.x, on.y); ok = Traffic::Stand(r.world, me) && Good(me, from) && (event ? Traffic::Walkable(r.world, me, on) : !r.world.Ray(me + Vec3(0.f, 0.f, 170.f), from + Vec3(0.f, 0.f, 150.f)).hit); }
						if (!ok) { continue; }
					}
					if (!Good(me, from) || skip-- > 0) { continue; }
					Alone(r, static_cast<int>(i));
					p.at = still ? p.at : s; p.way = way; p.wait = 0.f; p.hint = 0; p.pos = from; p.told = 0u;
					Busy(r);
					r.Teleport(me, DirYaw(from - me) + (facing ? 0.f : 180.f));
					p.shy = false;
					return static_cast<int>(i);
				}
			}
		}
	}
	return -1;
}
inline bool Wait(Rig& r, int party, float seconds) { for (float t = 0.f; t < seconds && !P(r, party).out; t += 1.f / 60.f) { r.Tick(); } return P(r, party).out; }
inline void Fell(Fighter& f) { f.act = Act::Dead; f.hp = f.t = 0.f; f.mv = nullptr; f.vel = {}; f.errand = false; }
/** Walks up to a group and speaks to it. */
inline bool Greet(Rig& r, int party)
{
	for (int k = 0; k < 60 * 80; ++k)
	{
		const Vec3 at = Lead(r, party);
		Pad p;
		if (Dist2D(at, r.g.stride.pos) > 200.f) { p.move = Norm(Flat(at - r.g.stride.pos)); p.sprint = Dist2D(at, r.g.stride.pos) > 1500.f; }
		if (r.g.prompt.verb == Verb::Hail && r.g.prompt.thing == party) { p.interact = true; r.Tick(p); return r.g.barter == party; }
		r.Tick(p);
	}
	return false;
}
inline int Xp(const Rig& r) { int all = r.g.prog.xp; for (int l = 0; l < r.g.prog.level; ++l) { all += Progress::CostOf(l); } return all; }
inline void Reload(Rig& r)
{
	r.g.prog.safe = r.g.stride.pos;
	std::string e; const std::string text = r.g.SaveText();
	CHECKM(r.g.LoadGame(text, "", e), "%s", e.c_str()); CHECKM(r.g.SaveText() == text, "a save changed by loading it");
}
/** Stands her on the way of a group again, wherever a load has put it. */
inline bool Meet(Rig& r, int i, float gap = 11600.f)
{
	Alone(r, i);
	Party& p = P(r, i);
	const float len = r.g.roads.Length(p), s = p.at + static_cast<float>(p.way) * gap;
	if (s < 0.f || s > len) { p.way = -p.way; }
	// On a short way the group would already be in sight wherever he stood. Then it starts from the far end.
	const bool brief = len < 1.5f * gap;
	if (brief) { p.at = p.way > 0 ? 0.f : len; p.pos = r.g.roads.Spot(p, p.at); }
	const Vec3 me = r.g.roads.Spot(p, Clamp(p.at + static_cast<float>(p.way) * gap, 0.f, len));
	Busy(r);
	// Nobody steps out of thin air in front of him, so on a short way he looks at the fields beside it.
	r.Teleport(me, DirYaw(p.pos - me) + (brief ? 75.f : 0.f)); p.shy = false; p.wait = 0.f;
	return Wait(r, i, 60.f);
}
