#include "ab/Cast.h"

namespace ab
{
/** The marks, lamps and posts of the courses, and boxes that have been emptied. */
void Cast::Courses(const Game& g)
{
	constexpr int kKey = kGhostKey - 580000;
	const Vec3 me = g.stride.pos;
	const auto Show = [&](int key, Piece p, const Vec3& at, const Rot& r, const Vec3& s) { models.push_back({key, false, static_cast<int>(p), at, r, s, Veil::None}); };
	for (size_t i = 0; i < g.quests.sources.size(); ++i)
	{
		const SourceDef& s = g.quests.sources[i];
		const int key = kKey + static_cast<int>(i) * 40;
		if (!s.box.empty())
		{
			const Thing& box = s.things.back();
			if (Dist2D(box.pos, me) < kFar && g.quests.Done(s.id)) { Show(key, Piece::ChestOpen, box.pos, {0.f, box.yaw, 0.f}, {0.62f, 0.62f, 0.62f}); }
			continue;
		}
		if (s.stone.empty() || Dist2D(s.mark, me) > kFar) { continue; }
		const bool on = g.trial.source == s.id;
		const Vec3 to = !s.targets.empty() ? s.targets[s.targets.size() / 2].at : s.course.size() > 1 ? s.course[1] : s.mark + Vec3(100.f, 0.f, 0.f);
		const Vec3 way = Norm(Flat(to - s.mark), {1.f, 0.f, 0.f});
		Show(key, Piece::Column, s.mark - way * 130.f, {0.f, DirYaw(way), 0.f}, {0.4f, 0.4f, 0.25f});
		for (size_t t = 0; t < s.targets.size(); ++t)
		{
			if (on && t < g.trial.down.size() && g.trial.down[t]) { continue; }
			const Vec3 at = TargetAt(s.targets[t], on ? g.trial.t : 0.f);
			Show(key + 1 + static_cast<int>(t), Piece::FareCoin, at, {0.f, DirYaw(s.mark - at), 0.f}, {2.1f, 2.1f, 2.1f});
		}
		if (s.kind == Found::Trial && s.how == TrialKind::Puzzle)
		{
			for (size_t l = 1; l < s.course.size(); ++l) { const bool lit = on && g.trial.glow == static_cast<int>(l) - 1; Show(key + static_cast<int>(l) + (lit ? 20 : 0), lit ? Piece::LampLit : Piece::Lamp, s.course[l], {0.f, DirYaw(s.mark - s.course[l]), 0.f}, {0.55f, 0.55f, 0.55f}); }
		}
	}
}
} // namespace ab
