// What the camera sees past: posts and signs between it and Ren thin out while they would hide him.
#include "ab/Game.h"

namespace ab
{
void Game::SeePast(float dt)
{
	static constexpr float kLeft = 0.14f;      // so much of it stays, and he knows that there is something
	std::vector<int> now;
	if (world && phase != Phase::Title) { world->Between(lens.eye, stride.pos, now, stride.Riding() ? 280.f : 180.f); }
	for (const int i : now) { if (std::none_of(thinned.begin(), thinned.end(), [i](const Veiled& v) { return v.item == i; })) { thinned.push_back({i, 1.f}); } }
	for (Veiled& v : thinned)
	{
		// It goes at once and comes back slowly, or a row of posts would flicker past.
		const bool hides = std::binary_search(now.begin(), now.end(), v.item);
		v.show = Clamp(v.show + dt * (hides ? -7.f : 2.5f), hides ? kLeft : 0.f, 1.f);
	}
	thinned.erase(std::remove_if(thinned.begin(), thinned.end(), [&now](const Veiled& v) { return v.show >= 1.f && !std::binary_search(now.begin(), now.end(), v.item); }), thinned.end());
}
} // namespace ab
