// What the six guardians of the Orchard, the Mirror Coast and Stillwater do besides their blows.
#include "DuelDelta.h"

namespace ab
{
namespace
{
constexpr float kRootTime = 7.5f;       // the light of a root is this long on its way
constexpr float kNoonWarn = 2.6f, kNoonEnd = 5.2f;
constexpr float kReadTime = 5.2f;
constexpr float kFirstPass = 0.7f;      // the coin is held up this long before it moves

/** Rings of props grow with the arena, but never so wide that a runner could not cross in time. */
float DeltaRingAt(float arena, float share, float most) { return std::min(arena * share, most); }
const Move& DeltaMoveOf(Boss b, const char* id, int& index)
{
	const std::vector<BossMove>& m = GetBoss(b).moves;
	for (size_t i = 0; i < m.size(); ++i) { if (std::string_view(m[i].move.id) == id) { index = static_cast<int>(i); return m[i].move; } }
	index = 0;
	return m.front().move;
}
bool DeltaIs(const Move* m, const char* id) { return m && std::string_view(m->id) == id; }
float PassGap(int phase) { return phase > 0 ? 0.40f : 0.58f; }

/** Her cut in his hand: the same shape and direction, slower to start, longer, and never one that cannot be parried. */
Move Copied(const Move& from)
{
	Move m = from;
	m.id = "arch_copy";
	const float lead = 0.80f, slow = 1.45f, first = from.FirstHit();
	for (Strike& s : m.strikes)
	{
		s.t0 = lead + (s.t0 - first) * slow; s.t1 = std::max(s.t0 + 0.02f, lead + (s.t1 - first) * slow);
		s.damage = Clamp(s.damage * 0.55f, 11.f, 24.f); s.guard = Clamp(s.guard, 14.f, 38.f); s.push = 200.f;
		s.flags = static_cast<uint16_t>(s.flags & (SF_Heavy | SF_Thrust));
		if (s.shape == Shape::Shot) { s.speed = Clamp(s.speed, 900.f, 1800.f); s.reach = 3000.f; s.flags |= SF_Spirit; }
		else if (s.shape == Shape::Disc) { s.a0 *= 1.5f; s.reach = std::max(s.reach * 1.35f, 210.f); }
		else { s.reach = std::max(s.reach * 1.55f, 340.f); s.width = std::max(s.width, 44.f); }
	}
	const Shape shape = m.strikes.empty() ? Shape::Arc : m.strikes.front().shape;
	m.cue = shape == Shape::Thrust ? Cue::TwoTaps : shape == Shape::Disc ? Cue::RaisedArms : shape == Shape::Shot ? Cue::Fan : Cue::RaisedElbow;
	if (m.clip == Clip::Plunge) { m.clip = Clip::Overhead; }
	m.lunge = std::max(from.lunge, 0.f) * 1.4f + 160.f; m.turn = 220.f;
	m.total = m.LastHit() + 0.5f; m.chainAt = m.cancelAt = 0.f;
	return m;
}
} // namespace

void FarB::Start(Duel& d, float arena)
{
	d.delta = DeltaFight();
	const Vec3 mid = d.boss.centre;
	const auto Put = [&d, &mid](PropKind k, int i, float yaw, float r, float radius, float height, float hp, bool open)
	{
		d.AddProp(k, mid + YawDir(yaw) * r, radius, height, hp, 1e9f, i);
		d.props.back().yaw = yaw; d.props.back().open = open;
	};
	switch (d.boss.id)
	{
	case Boss::Graftmother: for (int i = 0; i < 5; ++i) { Put(PropKind::Root, i, 36.f + 72.f * static_cast<float>(i), DeltaRingAt(arena, 0.60f, 920.f), 52.f, 210.f, 40.f, false); } d.delta.wait = 6.f; break;
	case Boss::WaxNotary:
		for (int i = 0; i < 3; ++i) { Put(PropKind::SealStand, i, 60.f + 120.f * static_cast<float>(i), DeltaRingAt(arena, 0.48f, 900.f), 46.f, 170.f, 30.f, true); }
		d.delta.mode = d.rng.I(3); d.delta.wait = 15.f;
		break;
	case Boss::Lensmaker:
		Put(PropKind::SunLamp, 0, 0.f, 0.f, 60.f, 620.f, 1.f, false);
		Put(PropKind::Reflector, 0, d.rng.R(0.f, 360.f), DeltaRingAt(arena, 0.42f, 700.f), 115.f, 250.f, 1.f, false);
		d.delta.turn = d.rng.P(0.5f) ? 1.f : -1.f; d.delta.wait = 7.f;
		break;
	case Boss::ReefKnight: Put(PropKind::AnchorFoot, 0, 0.f, 0.f, 58.f, 120.f, 80.f, false); break;
	case Boss::Archivist: d.delta.wait = 8.f; break;
	case Boss::KeeperOfFares: d.delta.wait = 7.f; d.delta.hand = d.rng.I(2); break;
	default: break;
	}
}

void FarB::Leave(Duel& d, float seconds)
{
	for (Prop& p : d.props) { if (Mine(p.kind)) { p.life = std::min(p.life, seconds); p.open = false; } }
	d.delta = DeltaFight();
}

bool FarB::Allows(const Duel& d, const Fighter& f, const BossMove& m)
{
	if (!Mine(f.boss)) { return true; }
	if (m.weight <= 0.f) { return false; }
	const int i = static_cast<int>(&m - GetBoss(f.boss).moves.data());
	switch (f.boss)
	{
	case Boss::WaxNotary: return i >= 6 || i / 2 == d.delta.mode;                 // two blows to a clause, and the decree
	case Boss::ReefKnight: return !DeltaIs(&m.move, "reef_wake") || d.delta.mode == 0;
	default: return true;
	}
}

float FarB::Turn(const Duel& d, const Fighter& f)
{
	if (f.boss == Boss::ReefKnight && d.delta.mode == 2) { return 0.32f; }
	if (f.boss == Boss::KeeperOfFares && d.delta.mode == 2) { return 0.50f; }
	return 1.f;
}
float FarB::Pace(const Duel& d, const Fighter& f)
{
	if (f.boss == Boss::KeeperOfFares && d.delta.mode == 2) { return 0.35f; }
	return 1.f;
}

bool Duel::Shaded(const Vec3& p) const
{
	const Prop *lamp = nullptr, *dish = nullptr;
	for (const Prop& q : props) { if (q.life > 0.f) { if (q.kind == PropKind::SunLamp) { lamp = &q; } if (q.kind == PropKind::Reflector) { dish = &q; } } }
	if (!lamp || !dish) { return false; }
	// The shadow widens with distance, as any shadow of a lamp does, and is lost in the glare in the end.
	const Vec3 out = Flat(dish->pos - lamp->pos), n = Norm(out), to = Flat(p - lamp->pos);
	const float r = std::max(Len2D(out), 1.f), along = Dot(to, n), side = std::fabs(Dot(to, Vec3(-n.y, n.x, 0.f)));
	return along > r - 40.f && along < r + 760.f && side < dish->radius * along / r + 10.f;
}

float FarB::Ward(Duel& d, Fighter& f, const Vec3& from, float& guard, bool& deflect, const char*& why)
{
	DeltaFight& z = d.delta;
	switch (f.boss)
	{
	case Boss::Graftmother: if (z.lit > 0) { guard *= 0.4f; why = "The root feeds her"; return 0.45f; } guard *= 0.7f; return 0.7f;
	case Boss::WaxNotary: guard *= 0.4f; why = "The deed holds"; return 0.35f;
	case Boss::Lensmaker: if (f.act == Act::Attack && DeltaIs(f.mv, "lens_noon")) { guard *= 0.3f; why = "The glare hides him"; return 0.2f; } guard *= 0.5f; return 0.42f;
	case Boss::ReefKnight: if (z.mode != 2) { guard *= 0.3f; why = "The tide holds him up"; return 0.25f; } guard *= 0.4f; why = "Strike the foot he stands on"; return 0.40f;
	case Boss::Archivist: if (f.act == Act::Attack && DeltaIs(f.mv, "arch_read")) { guard *= 0.3f; why = "He is reading"; return 0.25f; } guard *= 0.5f; return 0.42f;
	case Boss::KeeperOfFares:
	{
		if (z.mode != 2) { guard *= 0.5f; why = "The scales are even"; return 0.4f; }
		const float side = Wrap180(DirYaw(from - f.pos) - f.yaw);
		if (std::fabs(side) < 28.f) { guard *= 0.2f; deflect = true; why = "Choose a hand and go round to it"; return 0.12f; }
		const bool coin = (side > 0.f) == (z.hand == 1);
		z.mode = 0; z.t = 0.f;
		if (!coin) { z.wait = d.boss.phase > 0 ? 9.f : 11.f; d.ExposeBoss(f, 5.4f, "That hand was empty"); return 1.2f; }
		// Change is given at once, and it can be seen coming.
		z.wait = 7.f; deflect = true; guard = 0.f; why = "She struck the coin";
		f.guard = std::min(f.maxGuard, f.guard + f.maxGuard * 0.35f);
		int at = 0;
		const Move& toll = DeltaMoveOf(f.boss, "fare_toll", at);
		d.FoeBegin(f, toll, at);
		return 0.05f;
	}
	default: return 1.f;
	}
}

bool FarB::Target(const Duel& d, const Prop& p, const Vec3& from)
{
	if (!p.open) { return false; }
	if (p.kind != PropKind::AnchorFoot) { return p.kind == PropKind::Root || p.kind == PropKind::SealStand; }
	const Fighter* f = d.Find(d.boss.fighter);
	return f && std::fabs(Wrap180(DirYaw(from - f->pos) - DirYaw(p.pos - f->pos))) < 95.f;   // not through his own legs
}

bool FarB::Broken(Duel& d, Prop& p, Fighter& f)
{
	DeltaFight& z = d.delta;
	switch (p.kind)
	{
	case PropKind::Root:
		p.open = false; p.hp = 40.f; p.t = -14.f;   // bare for a while, then it can be lit again
		++z.cut;
		if (--z.lit > 0) { return true; }
		z.lit = 0;
		z.wait = d.boss.phase > 0 ? 8.f : 9.f;
		if (z.cut >= z.passes) { d.ExposeBoss(f, d.boss.phase > 0 ? 5.6f : 4.6f, "The graft is cut"); }
		return true;
	case PropKind::SealStand:
	{
		p.open = false; p.hp = 30.f;
		if (p.order == z.mode)
		{
			for (Prop& q : d.props) { if (q.kind == PropKind::SealStand) { q.open = false; q.hp = 30.f; q.t = -11.f; } }
			z.wait = 0.f;     // he stands up in another clause
			d.ExposeBoss(f, 5.2f, "The deed is void");
			return true;
		}
		// The wrong mark: hot wax, and the deed is bound tighter.
		p.t = -7.f;
		f.guard = std::min(f.maxGuard, f.guard + f.maxGuard * 0.4f);
		Later l;
		l.t = 0.85f; l.from = f.id; l.pos = p.pos; l.serial = d.nextSerial++; l.tag = "wax"; l.clip = Clip::Raise;
		l.strike.shape = Shape::Disc; l.strike.reach = 250.f; l.strike.damage = 16.f; l.strike.guard = 26.f; l.strike.push = 260.f; l.strike.flags = SF_Heavy | SF_Fire;
		d.later.push_back(l);
		d.Emit(Ev::Telegraph, p.pos + Vec3(0.f, 0.f, 120.f), {}, f.id, static_cast<int>(Cue::Flash), 0.85f, "wrong seal");
		return true;
	}
	case PropKind::AnchorFoot:
		p.open = false; p.hp = 80.f;
		z.t = 0.f; z.mode = 3;     // the water comes back when he is up again
		d.ExposeBoss(f, 5.8f, "His footing goes");
		return true;
	default: return false;
	}
}

void FarB::Aim(Duel& d, const Vec3& move)
{
	d.delta.aim = -1;
	if (!d.boss.Active() || !Mine(d.boss.id)) { return; }
	const Fighter* f = d.Find(d.boss.fighter);
	if (!f || f->Open()) { return; }
	const Hero& h = d.hero;
	const bool steering = Len2D(move) > 0.3f;
	const float reach = std::min(d.HeroMoveReach(), 600.f) + 60.f, face = steering ? DirYaw(move) : h.yaw;
	float best = 1e9f;
	for (const Prop& p : d.props)
	{
		if (!p.alive || p.kind == PropKind::AnchorFoot || !Target(d, p, h.pos)) { continue; }
		const float gap = Dist2D(p.pos, h.pos) - p.radius - h.radius, off = std::fabs(Wrap180(DirYaw(p.pos - h.pos) - face));
		// Walking at it says so. Standing by it with the guardian further off says the same.
		const bool meant = steering ? off < 50.f : gap < Dist2D(f->pos, h.pos) - f->radius - h.radius;
		if (gap > reach || !meant || gap > best) { continue; }
		best = gap; d.delta.aim = p.id;
	}
	for (const Prop& p : d.props) { if (p.id == d.delta.aim) { d.hero.yaw = DirYaw(p.pos - h.pos); } }
}

bool FarB::Strikes(Duel& d, Fighter& f, const Strike& s, float t0, float t1)
{
	if (!Mine(f.boss) || s.damage > 0.f) { return false; }
	if (DeltaIs(f.mv, "graft_windfall") && t0 <= s.t0 && t1 > s.t0)
	{
		// Three windfalls: one where she stands and two beside her, never more than six on the ground.
		const float turn = d.rng.R(0.f, 360.f);
		int down = 0;
		for (const Prop& p : d.props) { down += p.kind == PropKind::Briar ? 1 : 0; }
		for (int i = 0; i < 3 && down < 6; ++i, ++down)
		{
			Vec3 at = d.hero.pos + (i ? YawDir(turn + 150.f * static_cast<float>(i)) * d.rng.R(330.f, 460.f) : Vec3());
			const Vec3 off = Flat(at - d.boss.centre);
			if (Len2D(off) > d.boss.radius * 0.86f) { at = d.boss.centre + Norm(off) * (d.boss.radius * 0.86f); }
			at.z = d.boss.centre.z;
			d.AddProp(PropKind::Briar, at, 165.f, 60.f, 0.f, 9.f, 0);
			d.props.back().t = 1.15f; d.props.back().yaw = turn + 40.f * static_cast<float>(i); d.props.back().open = false;
			d.Emit(Ev::Telegraph, at + Vec3(0.f, 0.f, 300.f), {}, f.id, static_cast<int>(Cue::Dive), 1.15f, "windfall");
		}
	}
	return true;
}

bool FarB::Finish(Duel& d, Fighter& f, const Move& m)
{
	DeltaFight& z = d.delta;
	int at = 0;
	switch (f.boss)
	{
	case Boss::Lensmaker:
		if (!DeltaIs(&m, "lens_noon")) { return false; }
		z.wait = d.boss.phase > 0 ? 12.f : 15.f;
		if (z.shade < (kNoonEnd - kNoonWarn) * 0.55f || !d.Shaded(d.hero.pos)) { return false; }
		d.ExposeBoss(f, 6.0f, "His own light blinds him");
		return true;
	case Boss::Archivist:
		if (DeltaIs(&m, "arch_read"))
		{
			for (Prop& p : d.props) { if (p.kind == PropKind::Page) { p.life = 0.f; } }
			z.mode = 0; z.wait = d.boss.phase > 0 ? 11.f : 14.f;
			z.copies = std::max(1, z.pages - z.caught);
		}
		else if (!DeltaIs(&m, "arch_copy")) { return false; }
		else { f.guard = std::min(f.maxGuard, f.guard + f.maxGuard * 0.18f); }   // practice makes him surer
		if (z.copies <= 0) { z.mode = 0; return false; }
		--z.copies;
		z.mode = 2;
		// Past half he turns the page between two copies, so they are not the same one twice.
		z.copy = Copied(z.last[d.boss.phase > 0 && !z.last[1].strikes.empty() ? z.copies % 2 : 0]);
		(void)DeltaMoveOf(f.boss, "arch_read", at);
		d.FoeBegin(f, z.copy, at);
		return true;
	case Boss::KeeperOfFares:
		if (!DeltaIs(&m, "fare_shuffle")) { return false; }
		z.mode = 2; z.t = 0.f;
		f.cool = 0.9f;
		d.Emit(Ev::Reveal, f.pos, {}, f.id, 0, 0.f, "Both hands shut");
		return true;
	default: return false;
	}
}

/** The light of a root goes to her heart. Every one that arrives closes a wound. */
void FarB::Graft(Duel& d, Fighter& f, float dt)
{
	DeltaFight& z = d.delta;
	std::vector<Prop*> bare;
	for (Prop& p : d.props)
	{
		if (p.kind != PropKind::Root) { continue; }
		if (p.open)
		{
			if (f.act != Act::Exposed) { p.t += dt / kRootTime; }
			if (p.t < 1.f) { continue; }
			p.open = false; p.t = -4.f; p.hp = 40.f;
			const float mend = f.maxHp * (z.passes > 1 ? 0.06f : 0.10f);
			f.hp = std::min(f.maxHp, f.hp + mend);
			d.Emit(Ev::HealDone, f.pos, {}, -1, 0, mend, "She mends");
			if (--z.lit <= 0) { z.lit = 0; z.wait = d.boss.phase > 0 ? 7.f : 8.f; }
		}
		else if (p.t < 0.f) { p.t = std::min(0.f, p.t + dt); }
		else { bare.push_back(&p); }
	}
	if (z.lit > 0 || f.act == Act::Exposed || z.wait > 0.f || bare.empty()) { return; }
	const int want = std::min(d.boss.phase > 0 ? 2 : 1, static_cast<int>(bare.size()));
	z.cut = 0; z.passes = want;
	for (int i = 0; i < want; ++i)
	{
		// Not the farthest one from her: it could not be reached between two blows.
		size_t pick = static_cast<size_t>(d.rng.I(static_cast<int>(bare.size())));
		for (size_t k = 0; k < bare.size(); ++k) { if (Dist2D(bare[pick]->pos, d.hero.pos) > 1700.f && Dist2D(bare[k]->pos, d.hero.pos) < 1700.f) { pick = k; } }
		Prop& p = *bare[pick];
		bare.erase(bare.begin() + static_cast<std::ptrdiff_t>(pick));
		p.open = true; p.t = 0.f; p.hp = 40.f;
		++z.lit;
		d.Emit(Ev::Telegraph, p.pos + Vec3(0.f, 0.f, 180.f), {}, f.id, static_cast<int>(Cue::Chant), kRootTime, "root");
		d.Emit(Ev::Reveal, p.pos, {}, -1, i, kRootTime, "A root lights up");
	}
}

void FarB::Notary(Duel& d, Fighter& f, float dt)
{
	DeltaFight& z = d.delta;
	z.sinceSeal += dt;
	for (Prop& p : d.props)
	{
		if (p.kind != PropKind::SealStand) { continue; }
		if (!p.open && p.t < 0.f && (p.t += dt) >= 0.f) { p.t = 0.f; p.open = true; d.Emit(Ev::Reveal, p.pos, {}, -1, p.order, 0.f, "A seal is set"); }
		// Past half his witnesses walk: the three marks go round the room.
		if (d.boss.phase > 0 && f.act != Act::Exposed) { p.yaw += 13.f * dt; const float r = Dist2D(p.home, d.boss.centre); p.pos = d.boss.centre + YawDir(p.yaw) * r; }
	}
	if (f.act == Act::Exposed) { z.t = 0.f; return; }
	// He does not change his mind while she is striking a seal.
	if (z.wait > 0.f || f.act != Act::Free || z.sinceSeal < 1.6f) { return; }
	z.mode = (z.mode + 1 + d.rng.I(2)) % 3; z.t = 0.f;
	z.wait = d.boss.phase > 0 ? 11.f : 15.f;
	f.cool = std::max(f.cool, 0.9f); f.mvIndex = -1;
	d.Emit(Ev::Reveal, f.pos, {}, f.id, z.mode, 0.f, "He turns to another clause");
}

void FarB::Lens(Duel& d, Fighter& f, float dt)
{
	DeltaFight& z = d.delta;
	const bool noon = f.act == Act::Attack && DeltaIs(f.mv, "lens_noon");
	for (Prop& p : d.props)
	{
		if (p.kind != PropKind::Reflector) { continue; }
		// Past half it turns back now and then. It slows down first, so nobody is left in the light without a sign.
		if (d.boss.phase > 0 && (p.t -= dt) <= 0.f) { p.t = d.rng.R(5.f, 8.f); z.pass = z.turn > 0.f ? -1 : 1; }
		if (z.pass != 0) { z.turn += static_cast<float>(z.pass) * 1.6f * dt; if (std::fabs(z.turn) >= 1.f && (z.turn > 0.f) == (z.pass > 0)) { z.turn = static_cast<float>(z.pass); z.pass = 0; } }
		const float r = Dist2D(p.home, d.boss.centre), speed = (d.boss.phase > 0 ? 210.f : 150.f) / std::max(r, 1.f) / kDeg;
		if (f.act != Act::Exposed) { p.yaw += speed * z.turn * dt; }
		p.pos = d.boss.centre + YawDir(p.yaw) * r;
	}
	if (!noon)
	{
		z.glare = 0.f;
		if (f.act != Act::Free || z.wait > 0.f) { return; }
		for (const Prop& p : d.props) { if (p.kind == PropKind::Reflector && Dist2D(p.pos, d.hero.pos) > 1700.f) { return; } } // never when the shadow cannot be reached in time
		int at = 0;
		const Move& m = DeltaMoveOf(f.boss, "lens_noon", at);
		z.shade = 0.f;
		d.FoeBegin(f, m, at);
		d.Emit(Ev::Reveal, d.boss.centre + Vec3(0.f, 0.f, 500.f), {}, -1, 0, kNoonWarn, "Noon is coming");
		return;
	}
	if (f.t < kNoonWarn || f.t > kNoonEnd) { return; }
	if (z.glare <= 0.f) { d.Emit(Ev::Floor, d.boss.centre, {}, 0, 0, kNoonEnd - kNoonWarn, "Noon"); }
	z.glare += dt;
	if (d.Shaded(d.hero.pos)) { z.shade += dt; return; }
	if (d.invincible || d.hero.act == Act::Dead) { return; }
	const float before = d.hero.hp;
	d.hero.hp -= (d.Two(ArmorSet::Kilnplate) ? 12.f : 20.f) * dt;
	if (static_cast<int>(before / 5.f) != static_cast<int>(d.hero.hp / 5.f)) { d.Emit(Ev::HeroHit, d.hero.pos, {}, -1, 1, 5.f, "burn"); }
	if (d.hero.hp > 0.f) { return; }
	Strike last;
	last.damage = 1.f; last.flags = SF_Unblockable;
	d.hero.invuln = 0.f;
	d.HurtHero(last, d.boss.centre, nullptr, nullptr);
}

void FarB::Reef(Duel& d, Fighter& f, float dt)
{
	DeltaFight& z = d.delta;
	Prop* foot = nullptr;
	for (Prop& p : d.props) { if (p.kind == PropKind::AnchorFoot) { foot = &p; } }
	if (!foot) { return; }
	const bool late = d.boss.phase > 0;
	foot->pos = f.pos + YawDir(f.yaw - 160.f) * (f.radius + 34.f); foot->yaw = f.yaw + 180.f; // the back foot, with the chain
	const float want = z.mode == 1 || z.mode == 2 ? 0.f : 1.f;
	if (z.mode == 2) { f.vel = {}; }   // the chain is short
	if (f.act == Act::Exposed) { z.tide = std::max(0.f, z.tide - dt); z.t = 0.f; return; }
	z.tide += Clamp(want - z.tide, -dt / 1.8f, dt / 1.8f);
	const auto Next = [&](int mode) { z.mode = mode; z.t = 0.f; };
	switch (z.mode)
	{
	case 0: if (z.t > (late ? 8.f : 10.f)) { Next(1); d.Emit(Ev::Telegraph, f.pos + Vec3(0.f, 0.f, 60.f), {}, f.id, static_cast<int>(Cue::Inhale), 1.8f, "ebb"); d.Emit(Ev::Reveal, f.pos, {}, f.id, 0, 0.f, "The water draws back"); } break;
	case 1: if (z.t > 1.8f) { Next(2); foot->open = true; foot->hp = 80.f; } break;
	case 2: if (z.t > (late ? 7.5f : 9.f)) { Next(3); foot->open = false; d.Emit(Ev::Wave, f.pos, {}, 3, 0, 0.f, "flood"); } break;
	default:
		// Past half the sea comes back in two breakers that cross the whole arena.
		if (late && z.pass != 1 && f.act == Act::Free) { z.pass = 1; int at = 0; const Move& m = DeltaMoveOf(f.boss, "reef_breaker", at); d.FoeBegin(f, m, at); }
		if (z.t > 1.8f && (!late || z.pass == 1)) { Next(0); z.pass = 0; }
		break;
	}
}

void FarB::Archive(Duel& d, Fighter& f, float dt)
{
	DeltaFight& z = d.delta;
	const bool reading = f.act == Act::Attack && DeltaIs(f.mv, "arch_read");
	if (!reading)
	{
		// Thrown out of his reading, he starts again later. Thrown off one copy, he goes on with the next.
		if ((z.mode == 1 && f.act != Act::Attack) || (z.mode == 2 && f.act == Act::Exposed)) { for (Prop& p : d.props) { if (p.kind == PropKind::Page) { p.life = 0.f; } } z.mode = 0; z.copies = 0; z.wait = std::max(z.wait, 5.f); }
		if (z.mode == 2 && f.act == Act::Free) { Finish(d, f, z.copy); }
		if (z.mode != 0 || f.act != Act::Free || z.wait > 0.f) { return; }
		if (z.last[0].strikes.empty()) { z.last[0] = GetWeapon(d.hero.Current()).light[0]; }
		int at = 0;
		const Move& m = DeltaMoveOf(f.boss, "arch_read", at);
		z.mode = 1; z.caught = 0; z.pages = d.boss.phase > 0 ? 4 : 3; z.copies = 0;
		d.FoeBegin(f, m, at);
		const float turn = d.rng.R(0.f, 360.f);
		for (int i = 0; i < z.pages; ++i)
		{
			Vec3 p = d.hero.pos + YawDir(turn + 360.f / static_cast<float>(z.pages) * static_cast<float>(i) + d.rng.R(-20.f, 20.f)) * d.rng.R(280.f, 440.f);
			const Vec3 off = Flat(p - d.boss.centre);
			if (Len2D(off) > d.boss.radius * 0.88f) { p = d.boss.centre + Norm(off) * (d.boss.radius * 0.88f); }
			p.z = d.boss.centre.z;
			d.AddProp(PropKind::Page, p, 60.f, 40.f, 1.f, 1e9f, i);
			d.props.back().t = 0.9f + 0.75f * static_cast<float>(i); d.props.back().yaw = d.rng.R(0.f, 360.f); d.props.back().open = false; // seconds until it is down
		}
		d.Emit(Ev::Reveal, f.pos, {}, f.id, z.pages, 0.f, "He has written that down");
		return;
	}
	for (Prop& p : d.props)
	{
		if (p.kind != PropKind::Page || !p.alive) { continue; }
		p.t = std::max(0.f, p.t - dt);
		p.pos.z = p.home.z + p.t * 260.f;
		if (Dist2D(p.pos, d.hero.pos) > 115.f || p.pos.z > d.hero.pos.z + 210.f || d.hero.act == Act::Dead) { continue; }
		p.alive = false; p.life = 0.f;
		++z.caught;
		d.Emit(Ev::Mark, p.pos, {}, -1, z.caught, 0.f, "page");
	}
	if (z.caught < z.pages) { return; }
	z.mode = 0; z.copies = 0; z.wait = d.boss.phase > 0 ? 11.f : 14.f;
	d.ExposeBoss(f, 6.0f, "He loses his place");
}

void FarB::Fares(Duel& d, Fighter& f)
{
	DeltaFight& z = d.delta;
	const float gap = PassGap(d.boss.phase);
	if (z.mode == 0)
	{
		if (f.act != Act::Free || z.wait > 0.f) { return; }
		int at = 0;
		const Move& m = DeltaMoveOf(f.boss, "fare_shuffle", at);
		z.mode = 1; z.pass = 0; z.hop = false;
		z.passes = d.boss.phase > 0 ? 4 + d.rng.I(3) : 2 + d.rng.I(3);
		d.FoeBegin(f, m, at);
		f.hold = kFirstPass + gap * static_cast<float>(z.passes) + 0.35f;
		d.Emit(Ev::Reveal, f.pos, {}, f.id, z.hand, 0.f, "He holds up the coin");
		return;
	}
	if (z.mode == 1)
	{
		if (f.act != Act::Attack || !DeltaIs(f.mv, "fare_shuffle")) { z.mode = 0; z.wait = 4.f; return; }
		const float into = f.t - kFirstPass;
		if (into >= 0.f && z.pass < z.passes && into >= gap * static_cast<float>(z.pass))
		{
			// The coin of the pass before has landed. Now and then one jumps and falls back into the same palm.
			++z.pass;
			z.hop = d.rng.P(0.25f);
			if (!z.hop) { z.hand ^= 1; }
			d.Emit(Ev::Clack, f.pos + YawDir(f.yaw) * f.radius + Vec3(0.f, 0.f, f.height * 0.6f), YawRight(f.yaw) * (z.hand ? 1.f : -1.f), f.id, z.hop ? 1 : 0, gap, "coin");
		}
		if (f.t >= f.hold) { f.t = std::max(f.t, f.mv->total); }
		return;
	}
	// Shut hands open again by themselves. Nothing is won and nothing is lost.
	if (z.t > 8.f && f.act == Act::Free) { z.mode = 0; z.t = 0.f; z.wait = 6.f; }
}

Vec3 FarB::Coin(const Duel& d, const Vec3& left, const Vec3& right)
{
	const DeltaFight& z = d.delta;
	const Fighter* f = d.Find(d.boss.fighter);
	const Vec3& to = z.hand ? right : left;
	if (!f) { return to; }
	const Vec3 out = YawDir(f->yaw) * 40.f + Vec3(0.f, 0.f, 30.f);   // over the palm, and never behind his belly
	if (z.pass == 0) { return to + out; }
	const float gap = PassGap(d.boss.phase), u = Clamp01((f->t - kFirstPass - gap * static_cast<float>(z.pass - 1)) / (gap * 0.78f)), arc = std::sin(u * kPi);
	const Vec3& from = z.hop ? to : z.hand ? left : right;
	// The feint goes half of the way and drops back.
	return (z.hop ? Mix(to, z.hand ? left : right, 0.42f * arc) : Mix(from, to, u)) + out + YawDir(f->yaw) * (55.f * arc) + Vec3(0.f, 0.f, 95.f * arc);
}

void FarB::Rules(Duel& d, Fighter& f, float dt)
{
	d.delta.t += dt;
	d.boss.pose = 0;
	if (f.boss == Boss::WaxNotary && !f.Open()) { d.boss.pose = 3 + std::clamp(d.delta.mode, 0, 2); }
	if (f.boss == Boss::ReefKnight && d.delta.mode == 2 && f.act == Act::Free) { d.boss.pose = 2; }
	if (f.boss == Boss::KeeperOfFares && d.delta.mode > 0) { d.boss.pose = d.delta.mode == 1 ? 6 : f.act == Act::Free ? 1 : 0; }
	if (f.act != Act::Exposed) { d.delta.wait -= dt; }
	for (Prop& p : d.props)
	{
		// Briars: first a mark on the ground, then thorns. They hurt once in a while, so there is always time to walk out.
		if (p.kind != PropKind::Briar) { continue; }
		const float was = p.t;
		p.t -= dt;
		if (was > 0.f && p.t <= 0.f) { p.open = true; d.Emit(Ev::Eruption, p.pos, {}, -1, 0, p.radius, "windfall"); }
		if (p.t > 0.f || p.life < 0.3f || p.t > -p.hp || Dist2D(p.pos, d.hero.pos) > p.radius || d.hero.pos.z > p.pos.z + 70.f) { continue; }
		p.hp = 0.9f - p.t;       // the time of the next prick
		Strike s;
		s.damage = 7.f; s.push = 150.f; s.flags = SF_Unblockable | SF_Low;
		d.HurtHero(s, p.pos, nullptr, nullptr);
	}
	switch (f.boss)
	{
	case Boss::Graftmother: Graft(d, f, dt); break;
	case Boss::WaxNotary: Notary(d, f, dt); break;
	case Boss::Lensmaker: Lens(d, f, dt); break;
	case Boss::ReefKnight: Reef(d, f, dt); break;
	case Boss::Archivist: Archive(d, f, dt); break;
	case Boss::KeeperOfFares: Fares(d, f); break;
	default: break;
	}
}

float FarB::Vent(const Duel& d, const Fighter& f)
{
	switch (f.boss)
	{
	// The gate on his back shows how long the one in the arena will still be open, and lets go when he does.
	case Boss::LockWarden: return f.Open() ? 1.f : d.reed.stage == 2 && !d.reed.locks.empty() ? Clamp01(d.reed.locks.back().left / std::max(d.reed.locks.back().full, 0.1f)) : 0.f;
	// The ears fold back when there is nothing in them but falling stone.
	case Boss::CaveListener: return f.Open() || d.reed.masked ? 1.f : f.act == Act::Attack && DeltaIs(f.mv, "listener_roar") ? 0.8f : 0.f;
	// The shutters narrow before noon and are thrown open with it. Spent, he shuts them.
	case Boss::Lensmaker:
		if (f.Open()) { return 0.f; }
		return f.act == Act::Attack && DeltaIs(f.mv, "lens_noon") ? (f.t < kNoonWarn ? 0.2f : 1.f) : 0.6f;
	// Open palms while the coin is on its way, two fists when he asks where it is.
	case Boss::KeeperOfFares: return f.Open() ? 0.7f : d.delta.mode == 1 ? 1.f : d.delta.mode == 2 ? 0.f : 0.45f;
	default: return 0.f;
	}
}

BossSign Duel::BossSays() const
{
	if (!boss.Active()) { return {}; }
	const Fighter* f = Find(boss.fighter);
	if (!f || f->act == Act::Dead) { return {}; }
	const bool acts = f->act == Act::Attack && f->mv;
	switch (boss.id)
	{
	case Boss::Graftmother:
	{
		float most = 0.f;
		for (const Prop& p : props) { if (p.kind == PropKind::Root && p.open) { most = std::max(most, p.t); } }
		return delta.lit > 0 ? BossSign{delta.lit > 1 ? "Two roots are lit" : "A root is lit", 1.f - most, delta.passes, delta.cut} : BossSign{};
	}
	case Boss::WaxNotary: { static const char* clause[3] = {"The cutting clause", "The pressing clause", "The reading clause"}; return f->Open() ? BossSign{} : BossSign{clause[std::clamp(delta.mode, 0, 2)], 0.f, 0, 0}; }
	case Boss::Lensmaker: if (acts && DeltaIs(f->mv, "lens_noon")) { return f->t < kNoonWarn ? BossSign{"Noon is coming", 1.f - f->t / kNoonWarn, 0, 0} : BossSign{Shaded(hero.pos) ? "In the shadow" : "Noon", Clamp01((kNoonEnd - f->t) / (kNoonEnd - kNoonWarn)), 0, 0}; } return {};
	case Boss::ReefKnight: { static const char* water[4] = {"High water", "The water draws back", "Low water", "The water comes back"}; return {water[std::clamp(delta.mode, 0, 3)], delta.tide, 0, 0}; }
	case Boss::Archivist: if (acts && DeltaIs(f->mv, "arch_read")) { return {"Catch the pages", Clamp01(1.f - f->t / kReadTime), delta.pages, delta.caught}; } return delta.mode == 2 ? BossSign{"In your hand", 0.f, 0, 0} : BossSign{};
	case Boss::KeeperOfFares: return delta.mode == 1 ? BossSign{"Watch the coin", 0.f, 0, 0} : delta.mode == 2 ? BossSign{"Both hands are shut", Clamp01(1.f - delta.t / 8.f), 0, 0} : BossSign{};
	default: return {};
	}
}
} // namespace ab
