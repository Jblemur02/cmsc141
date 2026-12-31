#include "ab/Cast.h"
#include "ab/Items.h"

namespace ab
{
/** A loose thing, out of the pieces its word stands for. */
void Cast::Item(int key, const std::string& look, const Vec3& at, float yaw)
{
	int k = 0;
	for (const ItemPart& p : ItemOf(look))
	{
		const Vec3 to = at + YawDir(yaw) * p.at.x + YawRight(yaw) * p.at.y + Vec3(0.f, 0.f, p.at.z);
		models.push_back({key + k++, false, static_cast<int>(p.piece), to, {p.rot.pitch, p.rot.yaw + yaw, p.rot.roll}, p.scale, Veil::None});
	}
}

void Cast::Story(float dt, const Game& g)
{
	const Vec3 me = g.stride.pos;
	// In his hands, and in front of him on the water when he swims with it.
	if (!g.quests.hands.empty())
	{
		if (const Thing* t = g.world->FindThing(g.quests.hands))
		{
			const bool wet = g.stride.gait == Gait::Swim;
			Item(kGhostKey - 480000, t->text, me + YawDir(g.stride.yaw) * (wet ? 92.f : 42.f) + Vec3(0.f, 0.f, wet ? 118.f : 88.f), g.stride.yaw);
		}
	}
	const std::vector<FolkWheel>& wheels = g.quests.folk.wheels;
	spun.resize(wheels.size(), 0.f);
	for (size_t i = 0; i < wheels.size(); ++i)
	{
		const FolkWheel& r = wheels[i];
		if (Dist2D(r.at, me) > 150000.f || (!r.only.empty() && !g.quests.Holds(r.only))) { continue; }
		if (g.quests.Holds(r.when)) { spun[i] = std::fmod(spun[i] + r.turn * dt, 360.f); }
		models.push_back({kGhostKey - 490000 - static_cast<int>(i), false, static_cast<int>(r.piece), r.at, {0.f, Wrap180(r.yaw + (r.upright ? 0.f : spun[i])), r.upright ? spun[i] : 0.f}, r.scale, Veil::None});
	}
	for (const Game::Extra& e : g.extras)
	{
		if (Dist2D(e.pos, me) > kFar) { continue; }
		if (e.cart != Piece::Count) { models.push_back({kGhostKey - 470000 + e.key, false, static_cast<int>(e.cart), e.cartPos, {0.f, e.cartYaw, 0.f}, {1.f, 1.f, 1.f}, Veil::None}); continue; }
		Body& b = Take(kGhostKey - 440000 + e.key, e.look);
		b.pose.pos = e.pos; b.pose.armed = false; b.pose.vel = e.vel;
		b.pose.yaw = b.fresh ? e.yaw : b.pose.yaw + Wrap180(e.yaw - b.pose.yaw) * (1.f - std::exp(-7.f * dt));
		b.pose.low = e.low;
		if (e.mule < 0) { continue; }
		// A beast of burden has a skeleton of its own, as the horses have.
		if (!b.steed) { b.steed = std::make_unique<HorseRig>(); b.steed->Reset(Mount::Flint); }
		HorseInput in;
		in.pos = e.pos; in.yaw = b.pose.yaw; in.pace = Dot(Flat(e.vel), YawDir(in.yaw)); in.side = Dot(Flat(e.vel), YawRight(in.yaw)); in.grounded = true;
		b.steed->Tick(dt, in, g.probe);
	}
}
} // namespace ab
