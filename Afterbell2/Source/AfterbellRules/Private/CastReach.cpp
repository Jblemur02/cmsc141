// The moving parts of what a good shot makes use of: a load on its rope, what is left of it on the ground, and a locker.
#include "ab/Cast.h"

namespace ab
{
void Cast::Reaches(const Game& g)
{
	constexpr int kKey = kRoadKey - 10000;       // after the marks, before the first traveller
	const float clock = static_cast<float>(std::fmod(g.Clock(), 3600.0));
	const auto Show = [&](int key, Piece p, const Vec3& at, const Rot& r, bool solid) { Model m; m.key = key; m.mesh = static_cast<int>(p); m.pos = at; m.rot = r; m.solid = solid; models.push_back(m); };
	for (size_t i = 0; i < g.world->reachMarks.size() && i < g.reachState.marks.size(); ++i)
	{
		const ReachMark& m = g.world->reachMarks[i];
		const ReachState::One& s = g.reachState.marks[i];
		if (m.kind == SpotKind::Bell || Dist2D(m.pos, g.stride.pos) > 26000.f) { continue; }
		const int key = kKey + static_cast<int>(i);
		if (m.kind == SpotKind::Plate) { Show(key, s.on && s.t > 0.3f ? Piece::LockerOpen : Piece::Locker, m.box, {0.f, m.boxYaw, 0.f}, true); continue; }
		if (s.down) { Show(key, Piece::LoadSpill, m.box, {0.f, m.yaw, 0.f}, false); continue; }
		// It hangs still enough to be hit, and turns a little in the wind.
		const float fall = s.on ? std::min(kLoadHigh, 0.5f * 980.f * s.t * s.t) : 0.f, sway = s.on ? 0.f : std::sin(clock * 0.7f + static_cast<float>(i));
		Show(key, Piece::HoistLoad, m.box + Vec3(0.f, 0.f, kLoadHigh - fall), {0.6f * sway, m.yaw + 3.f * sway, s.on ? 9.f * s.t : 0.f}, !s.on);
	}
}
} // namespace ab
