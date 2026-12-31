// The moving parts of elemental places, and what the powers put into the world.
#include "ab/Cast.h"

namespace ab
{
void Cast::Fieldworks(const Game& g)
{
	constexpr float kSeen = 26000.f;
	const Vec3 me = g.stride.pos;
	const float clock = static_cast<float>(std::fmod(g.Clock(), 3600.0));
	const auto Show = [&](int key, Piece p, const Vec3& at, const Rot& r, const Vec3& s, bool solid, Veil veil = Veil::None)
	{
		Model m;
		m.key = key; m.mesh = static_cast<int>(p); m.pos = at; m.rot = r; m.scale = s; m.veil = veil; m.solid = solid;
		models.push_back(m);
	};
	for (size_t i = 0; i < g.world->marks.size(); ++i)
	{
		const WorkMark& m = g.world->marks[i];
		if (Dist2D(m.pos, me) > kSeen) { continue; }
		const MarkRun::State& s = g.marks.marks[i];
		const int key = kMarkKey + static_cast<int>(i);
		const Vec3 k(m.size, m.size, m.size);
		const Rot r{0.f, m.yaw, 0.f};
		switch (m.kind)
		{
		case MarkKind::Brazier: Show(key, s.on == (m.element == Element::Fire) ? Piece::BrazierLit : Piece::Brazier, m.pos, r, k, true); break;
		case MarkKind::Vines:
			if (!s.on) { Show(key, Piece::VineCurtain, m.pos, r, k, true); }
			// It shrivels upward as it burns.
			else if (s.t < 1.6f) { const float left = 1.f - Clamp01((s.t - 0.4f) / 1.2f) * 0.85f; Show(key, Piece::VineCurtain, m.pos + Vec3(0.f, 0.f, 316.f * (1.f - left) * m.size), r, {k.x, k.y, k.z * left}, true); }
			break;
		case MarkKind::Mill:
		{
			const float quick = s.on ? (m.field.empty() ? 46.f : 150.f) : 0.f;
			Show(key, Piece::MillSails, m.pos + (YawDir(m.yaw) * 262.f + Vec3(0.f, 0.f, 560.f)) * m.size, {0.f, m.yaw, std::fmod(clock * 11.f + std::fmod(s.t, 3600.f) * quick, 360.f)}, k, false);
			break;
		}
		case MarkKind::Raft:
		{
			const Vec3 at = g.RaftPos(i);
			const bool wet = s.on && at.z > World::Height(at.x, at.y) + 40.f;
			Show(key, Piece::Raft, at + Vec3(0.f, 0.f, wet ? 2.5f * std::sin(clock * 1.3f) : 0.f), {wet ? 0.8f * std::sin(clock * 0.9f) : 0.f, m.yaw, wet ? 0.9f * std::sin(clock * 1.1f) : 0.f}, k, true);
			break;
		}
		case MarkKind::Slab: if (!s.on) { Show(key, Piece::CrackedSlab, m.pos, r, k, true); } break;
		case MarkKind::Root:
		{
			// It unrolls: the lower part follows the thread down.
			const float down = s.on ? Clamp01(s.t / 0.5f) : 0.f;
			if (down < 1.f) { Show(key, Piece::RootUp, m.pos - Vec3(0.f, 0.f, 210.f * down * m.size), r, k, false); }
			else { Show(key, Piece::RootDown, m.pos, r, k, true); }
			break;
		}
		default: break;
		}
	}
	for (size_t i = 0; i < g.world->works.size(); ++i)
	{
		const Gatework& v = g.world->works[i];
		if (Dist2D(v.shut, me) > kSeen) { continue; }
		const float o = g.marks.works[i];
		const Vec3 shake = o > 0.f && o < 1.f ? YawRight(v.yaw) * (1.4f * std::sin(clock * 61.f)) : Vec3();
		Show(kMarkKey + 10000 + static_cast<int>(i), v.piece, g.WorksPos(i) + shake, {0.f, v.yaw, 0.f}, v.scale, true);
	}
	for (const MarkRun::Ice& e : g.marks.ice)
	{
		if (e.t < 0.f) { continue; }
		const WorkMark& m = g.world->marks[static_cast<size_t>(e.mark)];
		const float grow = Clamp01(0.35f + e.t / 0.18f), dip = Clamp01((e.t - 7.4f) / 0.6f);
		Show(kMarkKey + 20000 + e.mark * 64 + static_cast<int>(Dist2D(e.pos, m.pos) / 192.f), e.cracked ? Piece::IceCracked : Piece::IceSlab, e.pos + Vec3(0.f, 0.f, e.cracked ? 1.2f * std::sin(clock * 17.f + e.pos.x) - 7.f * dip : 0.f), {0.f, e.yaw, 0.f}, {grow, grow, 1.f}, true);
	}
	for (size_t i = 0; i < g.footholds.size(); ++i) { const Game::Foothold& f = g.footholds[i]; Show(kMarkKey + 9000 + static_cast<int>(i), f.left < 2.f ? Piece::IceCracked : Piece::IceSlab, f.pos, {0.f, f.yaw, 0.f}, {0.4f, 0.4f, 1.f}, true); }

	for (const Prop& p : g.duel.props)
	{
		if (!p.alive || p.life <= 0.f || Dist2D(p.pos, me) > kFar) { continue; }
		const int key = kMarkKey + 30000 + p.id % 10000 * 4;
		if (p.kind == PropKind::Rampart)
		{
			const int n = std::max(1, static_cast<int>(std::lround(p.radius * 2.f / 110.f)));
			const float sunk = 215.f * std::max(1.f - Clamp01(p.t / 0.16f), 1.f - Clamp01(p.life / 0.35f));
			for (int i = 0; i < n && i < 4; ++i) { Show(key + i, p.order == 1 ? Piece::IceWall : Piece::Rampart, p.pos + YawRight(p.yaw) * (110.f * (static_cast<float>(i) - static_cast<float>(n - 1) * 0.5f)) - Vec3(0.f, 0.f, sunk), {0.f, p.yaw, 0.f}, {1.f, 1.f, 1.f}, true); }
		}
		else if (p.kind == PropKind::Hedge) { const float up = std::min(Clamp01(p.t / 0.3f), Clamp01(p.life / 0.5f)); Show(key, Piece::BrambleHedge, p.pos, {0.f, p.yaw, 0.f}, {1.f, p.radius / 210.f, std::max(up, 0.05f)}, false); }
		else if (p.kind == PropKind::OilJar) { Show(key, Piece::OilJar, p.pos, {0.f, p.yaw, 0.f}, {1.f, 1.f, 1.f}, false); }
		else if (p.kind == PropKind::Mirage)
		{
			// Convincing from a distance: her own shape and walk, a little too bright.
			Body& b = Take(kGhostKey - 1 - p.id, Look::Ren);
			if (b.fresh) { b.pose = PoseOf(g.duel.hero, g.stride); b.pose.act = Act::Free; b.pose.move = nullptr; b.pose.gait = Gait::Ground; b.pose.grounded = true; }
			b.pose.pos = p.pos; b.pose.yaw = p.yaw; b.pose.vel = p.open ? YawDir(p.yaw) * 330.f : Vec3();
			b.main = b.pose.main; b.off = b.pose.off;
			b.veil = Veil::Pale; b.shadow = false; b.fade = 0.9f * Clamp01(p.life * 2.f);
		}
	}
}
} // namespace ab
