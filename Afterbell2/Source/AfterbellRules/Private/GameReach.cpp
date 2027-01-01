// What a good shot makes use of out in the world: watch bells, loads on a hoist, and plates with a locker behind them.
#include "ab/Game.h"
#include "ReachRun.h"

namespace ab
{
namespace
{
constexpr float kNear = 9000.f;          // no shot goes farther and still hits a thing this small
constexpr float kSwings = 6.f;           // seconds a struck bell needs to hang still
/** In the save: the load is down or the locker open, and its supplies are gone. */
std::string Taken(const std::string& id) { return id + "/got"; }
} // namespace

void Game::ReachReset()
{
	reachState.marks.assign(world->reachMarks.size(), {});
	reachState.rung.assign(world->outposts.size(), 0.f);
	duel.spots.clear(); duel.spotHits.clear();
	for (size_t i = 0; i < world->reachMarks.size(); ++i)
	{
		ReachState::One& s = reachState.marks[i];
		if (!prog.marks.count(world->reachMarks[i].id)) { continue; }
		s.on = s.down = true; s.t = 1.0e4f; s.got = prog.marks.count(Taken(world->reachMarks[i].id)) > 0;
	}
	ReachSolids();
}

/** Loads hang in the way of an arrow, and lockers stand in the way of everything. */
void Game::ReachSolids()
{
	for (size_t i = 0; i < world->reachMarks.size(); ++i)
	{
		const ReachMark& m = world->reachMarks[i];
		const int key = kReachKey + static_cast<int>(i);
		if (m.kind == SpotKind::Plate) { world->SetLoose(key, Piece::Locker, m.box, m.boxYaw); }
		else if (m.kind == SpotKind::Tie && !reachState.marks[i].on) { world->SetLoose(key, Piece::HoistLoad, m.box + Vec3(0.f, 0.f, kLoadHigh), m.yaw); }
		else { world->DropLoose(key); }
	}
}

/** Before the fight: what there is to hit from here. */
void Game::ReachReady()
{
	duel.spots.clear();
	if (!IsRanged(duel.hero.Current()) && duel.shots.empty()) { return; }
	const Vec3 me = stride.pos;
	const auto Add = [&](SpotKind k, int id, const Vec3& p, float radius, bool done) { ReachSpot s; s.kind = k; s.id = id; s.pos = p; s.radius = radius; s.done = done; duel.spots.push_back(s); };
	for (size_t i = 0; i < world->outposts.size(); ++i)
	{
		const Vec3 bell = world->outposts[i].bell + Vec3(0.f, 0.f, 330.f);
		if (Dist2D(bell, me) < kNear) { Add(SpotKind::Bell, -1 - static_cast<int>(i), bell, 98.f, reachState.rung[i] > 0.f); }
	}
	for (size_t i = 0; i < world->reachMarks.size(); ++i)
	{
		const ReachMark& m = world->reachMarks[i];
		if (Dist2D(m.pos, me) > kNear) { continue; }
		const ReachState::One& s = reachState.marks[i];
		const int id = static_cast<int>(i);
		if (m.kind == SpotKind::Bell) { Add(SpotKind::Bell, id, m.spot, 70.f, s.t > 0.f); continue; }
		if (m.kind == SpotKind::Tie) { Add(SpotKind::Tie, id, m.spot, 24.f, s.on); continue; }
		Add(SpotKind::Plate, id, m.spot, 90.f, false);
		ReachSpot& p = duel.spots.back();
		p.face = YawDir(m.yaw); p.wide = 92.f; p.tall = 72.f;
		Add(SpotKind::Latch, id, m.latch, 24.f, s.on);
	}
	// He looks at the thing and not at the sky behind it, once he knows what to do with it.
	const bool bells = book.Has(Ability::BellRinger), ties = book.Has(Ability::CutCord);
	for (const ReachSpot& s : duel.spots) { if (!s.done && ((s.kind == SpotKind::Bell && bells) || (s.kind == SpotKind::Tie && ties))) { duel.hung.push_back(s.pos); } }
}

void Game::ReachTick(float dt)
{
	for (float& t : reachState.rung) { t = std::max(0.f, t - dt); }
	for (const ReachHit& h : duel.spotHits)
	{
		if (h.id < 0) { reachState.rung[static_cast<size_t>(-1 - h.id)] = kSwings; continue; }
		ReachState::One& s = reachState.marks[static_cast<size_t>(h.id)];
		if (h.kind == SpotKind::Bell) { s.t = kSwings; continue; }
		if (s.on) { continue; }
		s.on = true; s.t = 0.f;
		prog.marks.insert(world->reachMarks[static_cast<size_t>(h.id)].id);
		wantSave = true;
		ReachSolids();
	}
	duel.spotHits.clear();

	int near_ = -1;
	float close = 1100.f;
	for (size_t i = 0; i < world->reachMarks.size(); ++i)
	{
		const ReachMark& m = world->reachMarks[i];
		ReachState::One& s = reachState.marks[i];
		if (m.kind == SpotKind::Bell) { s.t = std::max(0.f, s.t - dt); }
		else if (s.on && !s.got)
		{
			s.t += dt;
			if (!s.down && s.t >= (m.kind == SpotKind::Tie ? kLoadFalls : 0.35f)) { s.down = true; if (m.kind == SpotKind::Tie) { ReachRun::Crash(duel, m.box); } }
			// Walking up to it is enough: there is nothing to decide about a burst crate.
			const Vec3 at = m.kind == SpotKind::Tie ? m.box : m.box + YawDir(m.boxYaw) * 90.f;
			if (s.down && s.t > 0.5f && phase == Phase::Play && Dist2D(at, stride.pos) < 210.f && std::fabs(at.z - stride.pos.z) < 160.f)
			{
				s.got = true;
				prog.marks.insert(Taken(m.id));
				const int scrap = SalvageYield(m.scrap);
				prog.wardrobe.silver += m.silver; prog.wardrobe.salvage += scrap;
				Say(NoteKind::Reward, m.kind == SpotKind::Tie ? "The load" : "The locker", std::to_string(m.silver) + " silver, " + std::to_string(scrap) + " salvage.");
				Rounds(m.lots);
				GiveXp(40, m.name.c_str());
				wantSave = true;
			}
		}
		const float d = Dist(m.pos, stride.pos);
		if (d < close && !(s.on && m.kind != SpotKind::Bell)) { close = d; near_ = static_cast<int>(i); }
	}
	// Said once for each kind in a sitting, as the marks of the elements do it.
	if (near_ < 0 || duel.InFight() || trial.On() || !hinting || prog.ranged == Weapon::Count) { return; }
	const ReachMark& m = world->reachMarks[static_cast<size_t>(near_)];
	const Ability a = m.kind == SpotKind::Bell ? Ability::BellRinger : m.kind == SpotKind::Tie ? Ability::CutCord : Ability::BankShot;
	const bool has = book.Has(a);
	const uint32_t bit = 1u << (static_cast<int>(m.kind) + (has ? 4 : 0));
	if (reachState.told & bit) { return; }
	reachState.told |= bit;
	const char* const knows[3] = {"It has no rope. Struck from far away it calls every guard who has not seen you.", "One red tie holds the load. Hit it, and the load comes down.", "Hold a full pull, or aim until you are steady, and hit the ring. The shot goes on to the latch of the locker."};
	const char* const not_[3] = {"It has no rope. The skill Bell Ringer rings it with a shot, and the guards go to look.", "One red tie holds the load, too high for a hand. The skill Cut Cord severs it with a shot.", "The latch of the locker lies too deep for a straight shot. The skill Bank Shot goes by way of the plate."};
	const int k = m.kind == SpotKind::Bell ? 0 : m.kind == SpotKind::Tie ? 1 : 2;
	Say(NoteKind::Hint, m.name, has ? knows[k] : not_[k]);
}
} // namespace ab
