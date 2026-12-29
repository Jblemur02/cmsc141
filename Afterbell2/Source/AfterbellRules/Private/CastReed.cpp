// What stands, runs and falls in the six arenas of the delta, the expanse and the march.
#include "ab/Cast.h"
#include "Reed.h"

namespace ab
{
void Cast::Reed(const Game& g)
{
	const Duel& u = g.duel;
	const ReedFight& d = u.reed;
	const auto Stand = [&](int key, Piece piece, const Vec3& at, float yaw, float wide, float deep, float tall, Veil veil)
	{
		const KitMesh& k = GetPiece(piece);
		const Vec3 s(wide / std::max(std::max(k.hi.x, -k.lo.x), 1.f), deep / std::max(std::max(k.hi.y, -k.lo.y), 1.f), tall / std::max(k.hi.z, 1.f));
		models.push_back({key, false, static_cast<int>(piece), at, {0.f, yaw, 0.f}, s, veil});
	};
	for (const Prop& p : u.props)
	{
		if (!p.alive || p.life <= 0.f || !ReedProps(p.kind) || Dist2D(p.pos, g.stride.pos) > kFar) { continue; }
		const int key = kGhostKey - 100000 + p.id;
		switch (p.kind)
		{
		case PropKind::Basket:
		{
			// All of them are her, down to the last reed. Only the water knows better.
			Body& b = Take(kGhostKey - 1 - p.id, Look::BasketMaker);
			b.pose = PoseInput();
			b.pose.pos = p.pos; b.pose.yaw = p.yaw; b.pose.low = true; b.pose.armed = false;
			b.pose.vel = d.stage == 2 ? YawDir(p.yaw) * 200.f : Vec3();
			b.main = b.off = Gear::None; b.shadow = true; b.fade = Clamp01(p.life * 4.f);
			break;
		}
		case PropKind::Beast:
		{
			Body& b = Take(kGhostKey - 1 - p.id, Look::CopperBull);
			b.pose = PoseInput();
			b.pose.pos = p.pos; b.pose.yaw = p.yaw; b.pose.vel = YawDir(p.yaw) * (u.boss.Active() ? p.hp : 0.f); b.pose.armed = false;
			b.main = b.off = Gear::None; b.shadow = true; b.fade = Clamp01(p.life);
			break;
		}
		case PropKind::Rubble:
		{
			// It hangs as a speck, then it is there. Before it goes it sinks.
			const float fall = p.open ? 0.f : 2600.f * p.t * p.t + 60.f * p.t, sink = Clamp01(1.f - p.life / 0.5f) * p.height;
			if (!p.open && p.t > 0.9f) { break; }
			const float turn = p.yaw + 73.f * static_cast<float>(p.order) + (p.open ? 0.f : p.t * 300.f);
			Stand(key, Piece::Boulder, p.pos + Vec3(0.f, 0.f, fall - sink), turn, p.radius, p.radius * 0.9f, p.height, Veil::None);
			break;
		}
		case PropKind::Ridge:
		{
			if (p.t > 0.f) { break; }
			const float up = Clamp01(-p.t / 0.09f), down = Clamp01(p.life / 0.35f);
			Stand(key, Piece::Rock, p.pos - Vec3(0.f, 0.f, p.height * (1.f - std::min(up, down))), p.yaw + 47.f * static_cast<float>(p.order), p.radius, p.radius * 1.2f, p.height, Veil::None);
			break;
		}
		default: break;
		}
	}
	if (u.boss.Active() && u.boss.id == Boss::LockWarden && d.stage == 2)
	{
		// Two leaves of water to each gate, drawn together by his wheel.
		for (size_t i = 0; i < d.locks.size(); ++i)
		{
			const ReedFight::Lock& k = d.locks[i];
			const Vec3 r = YawRight(k.yaw);
			for (int s = 0; s < 2; ++s)
			{
				const float side = s ? 1.f : -1.f, inner = k.side + side * k.gap, outer = side * std::max(u.boss.radius, std::fabs(k.side) + 400.f), half = std::fabs(outer - inner) * 0.5f;
				Stand(kGhostKey - 400000 + static_cast<int>(i) * 2 + s, Piece::Wall, k.mid + r * ((inner + outer) * 0.5f), k.yaw, 16.f, half, 230.f, Veil::Echo);
			}
		}
	}
	for (size_t i = 0; i < u.reedArms.debts.size(); ++i)
	{
		const ReedArms::Debt& b = u.reedArms.debts[i];
		const Vec3 way = b.loose && b.t > 0.f && Dist(b.pos, b.was) > 1.f ? b.pos - b.was : u.hero.pos + Vec3(0.f, 0.f, 120.f) - b.pos;
		models.push_back({kGhostKey - 410000 + static_cast<int>(i), true, static_cast<int>(Gear::Arrow), b.pos, {std::atan2(way.z, std::max(Len2D(way), 1.f)) / kDeg, DirYaw(way), 0.f}, {1.f, 1.f, 1.f}, Veil::Gold});
	}
}
} // namespace ab
