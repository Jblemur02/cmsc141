// Light that is thrown by a mirror, and the small signs on things that want a tool.
#include "ab/Fx.h"
#include "ab/Game.h"

namespace ab
{
void Effects::CraftBuild(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g)
{
	const float now = static_cast<float>(std::fmod(g.Clock(), 3600.0));
	const Vec3 flat(0.f, 0.f, 1.f);
	const Tint warm{3.2f, 2.5f, 1.3f, 0.55f}, dull{1.2f, 1.1f, 0.9f, 0.22f}, sign{2.2f, 1.9f, 1.2f, 0.55f};
	for (size_t i = 0; i < g.world->crafts.size(); ++i)
	{
		const Craftwork& c = g.world->crafts[i];
		if (std::fabs(c.pos.x - eye.x) > 5000.f || std::fabs(c.pos.y - eye.y) > 5000.f) { continue; }
		const CraftRun::State& s = g.craft.works[i];
		if (c.kind == CraftKind::Mirror)
		{
			// The lamp always shines on the dish. What leaves it is a haze, until it has been polished.
			const Vec3 lamp = c.goal + flat * 205.f, heart = c.pos + flat * 150.f;
			const bool on = g.craft.beam == static_cast<int>(i);
			Line(lamp, heart, 7.f, on ? warm : dull, eye);
			if (on)
			{
				const float k = Clamp01(g.craft.shine);
				Line(heart, g.craft.spot, 11.f, {warm.r * 1.6f, warm.g * 1.6f, warm.b * 1.6f, 0.7f * k}, eye);
				Dot3(Sheet::Glow, g.craft.spot, 46.f + 50.f * g.craft.lit, {warm.r * 2.f, warm.g * 2.f, warm.b * 2.f, k}, right, up);
			}
			else { Line(heart, heart + YawDir(c.yaw) * 170.f, 30.f, {dull.r, dull.g, dull.b, 0.12f}, eye); }
		}
		if (c.kind == CraftKind::Stakes && s.left > 0.f)
		{
			// Ren knows where his line is. A glint runs along it.
			const Vec3 a = c.pos - YawRight(c.yaw) * kStakes + flat * 42.f, b = c.pos + YawRight(c.yaw) * kStakes + flat * 42.f;
			Dot3(Sheet::Glow, Mix(a, b, std::fmod(now * 0.6f, 1.f)), 9.f, sign, right, up);
		}
		if (c.kind == CraftKind::Crossing && s.done) { continue; }
		if (g.CraftSays(i).verb == Verb::None) { continue; }
		const float high = c.kind == CraftKind::Winch ? 205.f : c.kind == CraftKind::Hinge ? 190.f : c.kind == CraftKind::Wounded ? 130.f : c.kind == CraftKind::Plate ? 60.f : c.kind == CraftKind::Beacon ? 250.f : c.kind == CraftKind::Mirror ? 265.f : c.kind == CraftKind::Box ? 85.f : 110.f;
		const float pulse = 1.f + 0.2f * std::sin(now * 2.3f + static_cast<float>(i));
		Dot3(Sheet::Glow, (c.kind == CraftKind::Wounded ? s.at : c.pos) + flat * high, 15.f * pulse, sign, right, up);
		if (c.kind == CraftKind::Crossing) { Dot3(Sheet::Glow, c.goal + flat * high, 15.f * pulse, sign, right, up); }
	}
	// Over the head of the one who walks: how long the splint holds.
	if (g.craft.walker >= 0) { const Vec3 head = g.craft.pos + flat * 215.f; Circle(head, Norm(eye - head), 15.f, 3.f, {1.2f, 2.8f, 1.6f, 0.8f}, eye, 360.f * (1.f - Clamp01(g.craft.splint / g.ToolTime(ToolSeconds(CraftKind::Wounded)))), -90.f); }
}
} // namespace ab
