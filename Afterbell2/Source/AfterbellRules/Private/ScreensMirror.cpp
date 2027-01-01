// The window on the gear page through which he is seen, and the place the camera takes for it.
#include "ab/Game.h"
#include "ab/Screens.h"
#include "ScreenInk.h"

namespace ab
{
namespace
{
const Ink kCover{0.035f, 0.055f, 0.062f, 0.93f};
constexpr float kTall = 226.f;       // as many centimetres fit into the height of the window: his own, and what stands on a helmet
/** How far he has turned by himself, this long after he was last touched. */
float Idle(float t) { return 24.f * std::sin(t * 0.45f); }
} // namespace

void Screens::Cover(float x, float y, float gw, float gh)
{
	glassX = x; glassY = y; glassW = gw; glassH = gh;
	if (gw <= 0.f) { Back0(); return; }
	canvas.Box(0.f, 0.f, w, y, kCover); canvas.Box(0.f, y + gh, w, 1080.f - y - gh, kCover);
	canvas.Box(0.f, y, x, gh, kCover); canvas.Box(x + gw, y, w - x - gw, gh, kCover);
	// A little dusk at the edges, so that the window belongs to the page.
	const Ink dusk = kCover.Dim(0.75f), none = kCover.Dim(0.f);
	canvas.Fade(x, y, gw, 90.f, dusk, none); canvas.Fade(x, y + gh - 120.f, gw, 120.f, none, dusk);
	canvas.Frame(x, y, gw, gh, 2.f, kBronze.Dim(0.5f));
	if (click && Hot(x, y, gw, gh)) { dragging = true; dragX = in->px; }
	if (dragging)
	{
		turned += (in->px - dragX) * 0.45f - Idle(clock - turnedAt); dragX = in->px; turnedAt = clock;
		if (!held) { dragging = false; }
	}
	if (in->gamepad && std::fabs(in->rx) > 0.2f) { turned += in->rx * 2.2f - Idle(clock - turnedAt); turnedAt = clock; }
	turned = Wrap180(turned);
}

bool Screens::Mirror(const Game& g, Vec3& eye, float& yaw, float& pitch, float& fov) const
{
	if (Now() != Page::Gear || glassW <= 0.f || g.phase != Phase::Play) { return false; }
	const bool rides = g.stride.Riding();
	const Vec3 mid = g.stride.pos + Vec3(0.f, 0.f, rides ? 150.f : 101.f);
	const float tall = (rides ? 1.5f : 1.f) * kTall * 1080.f / glassH;    // what the whole picture shows at his distance
	// He is seen from a little to one side, which turns slowly until somebody turns him by hand.
	const Vec3 out = YawDir(g.stride.yaw + 22.f + Idle(clock - turnedAt) - turned);
	const float want = 430.f, open = g.probe ? g.probe->Reach(mid, mid + out * want, 18.f) * want : want;
	const float away = Clamp(open, 130.f, want);
	eye = mid + out * away + Vec3(0.f, 0.f, 10.f);
	fov = 2.f * std::atan(tall * 0.5f / away) / kDeg;
	// The camera looks past him, so that he stands in the window and not in the middle of the page.
	const float k = std::tan(fov * 0.5f * kDeg) / 540.f;
	yaw = Wrap180(DirYaw(mid - eye) - std::atan((glassX + glassW * 0.5f - w * 0.5f) * k) / kDeg);
	pitch = std::atan2(mid.z - eye.z, Len2D(mid - eye)) / kDeg + std::atan((glassY + glassH * 0.5f - 540.f) * k) / kDeg;
	return true;
}
} // namespace ab
