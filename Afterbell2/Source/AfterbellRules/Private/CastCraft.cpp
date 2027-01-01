// What his hands have moved, hung, rigged and left lying.
#include "ab/Cast.h"

namespace ab
{
void Cast::Craft(const Game& g)
{
	constexpr int kKey = kGhostKey - 600000;
	constexpr float kSeen = 26000.f;
	const Vec3 me = g.stride.pos;
	const auto Show = [&](int key, Piece p, const Vec3& at, const Rot& r, const Vec3& s, bool solid = false) { Model m; m.key = key; m.mesh = static_cast<int>(p); m.pos = at; m.rot = r; m.scale = s; m.solid = solid; models.push_back(m); };
	// A cord from a to b. The piece hangs down along its own z, so it is laid over.
	const auto Cord = [&](int key, const Vec3& a, const Vec3& b, float thick)
	{
		const Vec3 d = b - a;
		Show(key, Piece::LiftRope, b, {std::atan2(d.z, Len2D(d)) / kDeg - 90.f, DirYaw(d), 0.f}, {thick, thick, Len(d) / 1000.f});
	};
	for (size_t i = 0; i < g.world->crafts.size(); ++i)
	{
		const Craftwork& c = g.world->crafts[i];
		if (std::fabs(c.pos.x - me.x) > kSeen || std::fabs(c.pos.y - me.y) > kSeen) { continue; }
		const CraftRun::State& s = g.craft.works[i];
		const int key = kKey + static_cast<int>(i) * 48;
		if (c.leaf != Piece::Count) { float yaw = 0.f; const Vec3 at = g.LeafPos(i, yaw); Show(key, c.leaf, at, {0.f, yaw, 0.f}, c.size, true); }
		const Vec3 right = YawRight(c.yaw);
		switch (c.kind)
		{
		case CraftKind::Crossing:
		{
			const Vec3 up(0.f, 0.f, 92.f);
			if (!s.done)
			{
				// Two ends hang into the gap from either pair of posts.
				for (const float side : {-1.f, 1.f}) { for (const float end : {0.f, 1.f}) { const Vec3 foot = (end > 0.f ? c.goal : c.pos) + right * (side * 105.f) + YawDir(c.yaw) * (end > 0.f ? -26.f : 26.f); Show(key + 1 + static_cast<int>(side + 1.f) + static_cast<int>(end), Piece::LiftRope, foot + up, {}, {1.2f, 1.2f, 0.26f}); } }
				break;
			}
			const int n = SpanPieces(c);
			const float len = Dist2D(c.pos, c.goal) / static_cast<float>(n);
			for (int k = 0; k < n && k < 20; ++k)
			{
				const float a = static_cast<float>(k) / static_cast<float>(n), b = static_cast<float>(k + 1) / static_cast<float>(n);
				Show(key + 1 + k, Piece::Boardwalk, SpanAt(c, (a + b) * 0.5f), {0.f, c.yaw, 0.f}, {(len + 16.f) / 800.f, 0.6f, 0.05f}, true);
				if (k < 13) { for (const float side : {-1.f, 1.f}) { Cord(key + 21 + k * 2 + (side > 0.f ? 1 : 0), SpanAt(c, a) + right * (side * 98.f) + up, SpanAt(c, b) + right * (side * 98.f) + up, 1.f); } }
			}
			break;
		}
		case CraftKind::Stakes: if (s.left > 0.f) { const Vec3 up(0.f, 0.f, 42.f); Cord(key + 1, c.pos - right * kStakes + up, c.pos + right * kStakes + up, 0.45f); } break;
		case CraftKind::Plate: if (s.done || g.prog.crafted.count(c.id)) { Show(key + 1, Piece::Sacks, c.pos + Vec3(0.f, 0.f, 10.f), {0.f, c.yaw + 20.f, 0.f}, {1.1f, 1.1f, 1.3f}); } break;
		case CraftKind::Box: Show(key + 1, s.done ? Piece::ChestOpen : Piece::Chest, c.pos, {0.f, c.yaw, 0.f}, {0.85f, 0.85f, 0.85f}); break;
		default: break;
		}
	}
}
} // namespace ab
