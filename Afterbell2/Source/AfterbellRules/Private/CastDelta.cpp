// The loose models of the far shore's six guardians: roots, seals, the dish and its lamp, the anchor and the tide, pages, briars and the coin.
#include "DuelDelta.h"
#include "ab/Cast.h"

namespace ab
{
namespace
{
/** How far a thing that comes out of the ground has come. */
float DeltaGrown(float t, float over) { const float k = Clamp01(t / over); return k * (2.f - k); }
} // namespace

void Cast::Delta(const Game& g)
{
	const Duel& d = g.duel;
	const Vec3 me = g.stride.pos;
	const Fighter* lord = d.boss.Active() ? d.Find(d.boss.fighter) : nullptr;
	for (const Prop& p : d.props)
	{
		if (!p.alive || p.life <= 0.f || Dist2D(p.pos, me) > kFar) { continue; }
		Piece piece = Piece::Count;
		Vec3 at = p.pos, s(1.f, 1.f, 1.f);
		Rot turn(0.f, p.yaw, 0.f);
		const float leaving = Clamp01(p.life / 0.6f);
		switch (p.kind)
		{
		case PropKind::Root: piece = p.open ? Piece::RootLit : Piece::RootHeart; s.z = p.t < 0.f ? 0.62f : 1.f; break;    // a cut one hangs its head
		case PropKind::SealStand:
			piece = p.order == 0 ? Piece::SealCut : p.order == 1 ? Piece::SealPress : Piece::SealRead;
			turn.yaw = p.yaw + 180.f; if (!p.open) { turn.pitch = 76.f; at.z += 12.f; }      // it lies on its back while the wax is broken
			break;
		case PropKind::SunLamp: piece = Piece::SunLamp; break;
		case PropKind::Reflector: piece = Piece::SunDish; break;
		case PropKind::AnchorFoot: piece = Piece::AnchorFoot; if (lord) { turn.yaw = DirYaw(lord->pos - p.pos); } at.z -= 70.f * d.delta.tide; break;
		case PropKind::Page: piece = Piece::NamePage; s = {1.5f, 1.5f, 1.5f}; turn = {26.f * std::sin(p.t * 5.f), p.yaw + 150.f * p.t, 30.f * std::cos(p.t * 4.1f) * Clamp01(p.t * 3.f)}; at.z += 6.f; break;
		case PropKind::Briar: if (p.t > 0.f) { continue; } piece = Piece::Briar; s.z = DeltaGrown(-p.t, 0.25f) * leaving; break;
		case PropKind::Thorn: piece = Piece::ThornHedge; s.z = std::max(0.05f, DeltaGrown(p.t, 0.22f)) * leaving; s.x = s.y = 0.7f + 0.3f * DeltaGrown(p.t, 0.3f); break;
		default: continue;
		}
		models.push_back({kGhostKey - 100000 + p.id, false, static_cast<int>(piece), at, turn, s, Veil::None});
	}
	if (!lord || lord->act == Act::Dead) { return; }
	const DeltaFight& z = d.delta;
	if (d.boss.id == Boss::ReefKnight && z.tide > 0.02f)
	{
		const float r = d.boss.radius * (0.35f + 0.65f * z.tide) / 1000.f;
		models.push_back({kGhostKey - 99999, false, static_cast<int>(Piece::TideSheet), d.boss.centre + Vec3(0.f, 0.f, 2.f), {}, {r, r, 0.30f * z.tide}, Veil::None});
	}
	if (d.boss.id == Boss::KeeperOfFares && z.mode == 1)
	{
		const Body* b = Find(kFoeKey + lord->id);
		if (!b) { return; }
		models.push_back({kGhostKey - 99998, false, static_cast<int>(Piece::FareCoin), FarB::Coin(d, b->anim.World(Joint::HandL).pos, b->anim.World(Joint::HandR).pos), {0.f, lord->yaw + 25.f * std::sin(lord->t * 9.f), 0.f}, {1.5f, 1.5f, 1.5f}, Veil::None});
	}
}
} // namespace ab
