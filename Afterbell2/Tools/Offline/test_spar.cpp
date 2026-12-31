// The parry in the whole game, through the player's pad, against foes that fight as they always do. And the flash is on the weapon.
#include "ab/Prefs.h"
#include "ab/Spar.h"
#include "play.h"
using namespace bout;

int main()
{
	gJson = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	for (const float dt : {1.f / 60.f, 1.f / 30.f, 1.f / 144.f})
	{
		Play p; Spar s; s.foes = {Foe::Watchman, Foe::Halberdier, Foe::Hound, Foe::Veiled, Foe::Bulwark};
		int flashes = 0, off = 0; float worst = 0.f;
		for (float t = 0.f; t < 150.f; t += dt)
		{
			if (p.g.TimeScale() <= 0.f) { continue; }
			Pad pad; s.Before(p.g, pad, dt);
			p.g.events.clear(); p.Tick(pad, dt); s.After(p.g);
			p.cast.Tick(dt, p.g); p.fx.Tick(dt, p.g, p.cast);
			for (const Event& e : p.g.events)
			{
				if (e.type != Ev::Glint) { continue; }
				const Body* b = p.cast.Find(Cast::kFoeKey + e.a);
				if (!b || b->main == Gear::None) { continue; }
				Vec3 at, q; b->anim.Blade(at, q); const float best = Dist(p.fx.glint, Mix(at, q, 0.68f));
				++flashes; worst = std::max(worst, best); off += best > 45.f;
			}
		}
		std::printf("%3.0f frames a second: %s\n   %d flashes on a weapon, %.0f cm off at worst\n", static_cast<double>(1.f / dt), s.Report().c_str(), flashes, static_cast<double>(worst));
		using W = Spar::Way;
		for (const W w : {W::Standing, W::MidSwing, W::Late}) { const auto& t = s.tally[static_cast<int>(w)]; CHECKM(t.parried > 3 && t.hit == 0 && t.blocked == 0 && t.parried + t.cut >= t.tried - 1, "way %d: of %d blows %d parried, %d cut short, %d blocked, %d hit", static_cast<int>(w), t.tried, t.parried, t.cut, t.blocked, t.hit); }
		CHECK(s.ripostes > 5 && s.kills > 3);
		CHECKM(flashes > 10 && off == 0, "%d of %d flashes are not on the weapon", off, flashes);
	}
	return Done("spar");
}
