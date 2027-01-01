// Is any of them simply better? Every ranged weapon has a minute with a guard, a minute with an elite and a minute with a guardian,
// in hands that use its signature well, and is compared with its family at equal rarity, with each of the three for itself.
#include "far.h"

using namespace ab;
using namespace far;

namespace
{
constexpr float kMinute = 60.f;
enum Partner { Guard, Elite, Guardian, kPartners };
const char* const kWho[kPartners] = {"guard", "elite", "guardian"};

/** What a pair of hands remembers from one shot to the next. */
struct Hands
{
	Yard& y;
	int id;
	float done[4] = {-99.f, -99.f, -99.f, -99.f};
	int step = 0;
	/** True once every so many seconds. */
	bool Every(float seconds, int which = 0) { if (y.d.Now() - done[which] < seconds) { return false; } done[which] = y.d.Now(); return true; }
	Vec3 Foe() const { return y.d.Find(id)->pos; }
	float Off() const { return y.Far(id); }
	bool Strong() const { const Fighter* f = y.d.Find(id); return f->elite || f->IsBoss() || f->kind == Foe::Bulwark; }
	/** One shot with the string all the way back, however long the last one still keeps his hands busy. With `eye` he follows the man. */
	void Loose(float settle, bool eye)
	{
		if (!Pulls(GetRanged(y.arm).style)) { Shoot(y, settle, 0.f, eye ? id : -1); return; }
		y.in.aim = y.in.loose = true;
		const auto Look = [&] { if (eye) { PointAt(y, id); } y.Tick(); };
		for (int i = 0; i < 360 && (y.d.hero.aim.pull < 0.999f || y.d.hero.aim.recover > 0.f); ++i) { Look(); }
		for (float t = 0.f; t < settle; t += 1.f / 60.f) { Look(); }
		y.in.loose = false; Look(); Look();
	}
	void Plain() { Loose(0.f, true); }
	void At(const Vec3& p, float settle = 0.f) { PointAt(y, p); Loose(settle, false); }
	/** At the ground on the way to him, so far short of his feet. */
	void Short(float by) { const Vec3 f = Foe(), h = y.d.hero.pos; At(Vec3(f.x, f.y, 0.f) + Norm(Flat(h - f)) * by); }
};
using Habit = std::function<void(Hands&)>;

/** One turn of somebody who knows the weapon: whatever sets the signature up when it is worth it, and otherwise a plain shot. */
Habit Knows(Weapon w)
{
	switch (w)
	{
	case Weapon::RoofSparrow: return [](Hands& h) { h.y.Dodge({0.f, h.step++ % 2 ? 1.f : -1.f, 0.f}); h.Plain(); h.Plain(); h.Plain(); };
	case Weapon::Wicklighter: return [](Hands& h) { if (h.Every(11.f)) { h.At(Vec3(h.y.d.hero.pos + Vec3(330.f, 0.f, 0.f)), 0.8f); } else { h.Plain(); } };
	case Weapon::Kingfisher: return [](Hands& h) { if (h.Every(12.f)) { const Vec3 e = Eye(h.y), b = h.Foe() + Vec3(0.f, 0.f, 100.f); Vec3 p = Mix(e, b, e.z / (e.z + b.z)); p.z = 0.f; h.At(p); } else { h.Plain(); } };
	case Weapon::Ternwing: return [](Hands& h) { h.y.Jump(); h.Plain(); h.Plain(); while (h.y.in.airborne) { h.y.Tick(); } };
	case Weapon::WidowPine: return [](Hands& h) { h.y.in.covered = true; h.Plain(); };
	case Weapon::CinderKite: return [](Hands& h) { if (h.Every(6.f)) { h.y.in.aimPitch = Clamp(24.f + 46.f * (3000.f - h.Off() + 250.f) / 2550.f, 25.f, 69.f); h.Loose(0.f, false); } else { h.Plain(); } };
	case Weapon::RooksNest: return [](Hands& h) { if (h.Every(9.f)) { Snatch(h.y, GetRanged(h.y.arm).raise + GetRanged(h.y.arm).draw * 0.6f, 0.45f, h.id); } else { h.Plain(); } };
	case Weapon::FarShore: return [](Hands& h) { if (h.step++ % 2 == 0) { PointAt(h.y, h.id); h.y.in.aimPitch = 45.f; h.Loose(0.f, false); } else { h.Plain(); } };
	case Weapon::HindsLeap: return [](Hands& h) { if (h.Every(10.f)) { h.y.Jump(); } h.Plain(); };
	case Weapon::Oasis: return [](Hands& h) { if (h.Every(15.f)) { h.Short(200.f); } else { h.Plain(); } };
	case Weapon::HighTension: return [](Hands& h) {
		if (h.Every(8.f))
		{
			// R once for the bolt, and once more for the line.
			h.y.in.reload = true; h.y.Tick();
			for (int i = 0; i < 300 && (h.y.d.hero.act == Act::Reload || h.y.d.quiver->undone[static_cast<int>(h.y.arm)] > 0); ++i) { h.y.Tick(); }
			h.y.in.reload = true; h.y.Tick();
		}
		h.Plain();
	};
	case Weapon::CoalFinch: return [](Hands& h) { if (h.Every(3.5f)) { h.Short(260.f); } else { h.Plain(); } };
	case Weapon::SeedVault: return [](Hands& h) { if (!h.Strong() && h.Every(8.f)) { h.Short(260.f); } else { h.Plain(); } };      // no vine holds an elite
	case Weapon::GullsLuck: return [](Hands& h) { if (h.Off() > 460.f) { h.Short(h.Off() * 0.45f); } else { h.Plain(); } };      // nearer than that the stone goes straight in
	case Weapon::GutterStar: return [](Hands& h) { if (h.Every(8.f)) { h.At(h.Foe() + Vec3(150.f, 190.f, 0.f)); } else { h.Plain(); } };
	case Weapon::Flotsam: return [](Hands& h) { if (h.Every(8.f)) { h.Short(200.f); } else { h.Plain(); } };
	case Weapon::AirLoom: return [](Hands& h) { if (h.Every(10.f)) { const Vec3 f = h.Foe(); h.At({f.x - 220.f, f.y - 170.f, 0.f}); h.At({f.x - 220.f, f.y + 170.f, 0.f}); } else { h.Plain(); } };
	case Weapon::BlackGlass: return [](Hands& h) { if (h.Every(5.f)) { h.Short(200.f); } else { h.Plain(); } };
	case Weapon::BlueVein: return [](Hands& h) { if (h.y.d.boss.Active()) { h.Plain(); } else { h.Short(h.Off() * 0.5f); } };      // under a guard. A guardian of this size has none to go under
	case Weapon::PottersWheel: return [](Hands& h) {
		if (h.y.d.hero.aim.away <= 0.f) { h.Plain(); return; }
		for (int i = 0; i < 300 && h.y.d.hero.aim.away > 0.f; ++i)
		{
			PointAt(h.y, h.id); h.y.in.aim = true; h.y.in.loose = false;
			for (const Shot& s : h.y.d.shots) { if (s.hero && s.home && Dist(s.pos, h.y.d.hero.pos + Vec3(0.f, 0.f, 125.f)) < Len(s.vel) * 0.1f) { h.y.in.loose = true; } }
			h.y.Tick();
		}
		h.y.in.loose = false; h.y.Tick();
	};
	default: return [](Hands& h) { h.Plain(); };
	}
}
bool Wants(Weapon w) { return w == Weapon::Kingfisher || w == Weapon::GullsLuck || w == Weapon::Flotsam || w == Weapon::MoonPool; }

/** What one minute costs him. He walks at Ren and does not strike. */
struct Tally { float hurt = 0.f, posture = 0.f; int offs = 0, shots = 0; };
Tally Minute(Weapon w, Partner p, const Habit& habit)
{
	Yard y(w, 3u);
	Shore water; if (Wants(w)) { y.d.Bind(&y.book, &water); }
	StandIn world; if (w == Weapon::FinalWitness) { world.Add("rescue", {}); y.d.things = &world; }
	// A guardian who cannot reach him hardly feels a shot, so with him everybody stands nearer.
	const float apart = p == Guardian ? 560.f : GetRanged(w).style == Style::Chakram || GetRanged(w).style == Style::Thrown ? 750.f : 950.f;
	int id = -1;
	if (p == Guardian) { id = y.d.StartBoss(Boss::Bellkeeper, {apart, 0.f, 0.f}, 180.f, {}, 6000.f, false); }
	else { id = y.Put(p == Elite ? Foe::Bulwark : Foe::Watchman, apart, 0.f, true, false); }
	Tally t;
	Hands h{y, id};
	const float whole = 1e6f;
	{ Fighter& f = y.Of(id); f.hp = f.maxHp = whole; f.cool = 999.f; }
	y.log.clear();
	const float from = y.d.Now();
	while (y.d.Now() - from < kMinute)
	{
		for (int& n : y.d.bag.count) { n = 40; }
		habit(h);
		Fighter& f = y.Of(id);
		f.cool = 999.f;
		y.d.hero.hp = std::max(y.d.hero.hp, 90.f);
		if (!f.Alive()) { CHECKM(false, "%s ends the minute with a %s early", GetArm(w).name, kWho[p]); break; }
		f.aware = true;
		// He is let come to four steps, and then he is back where he came from: what lies on the ground between them stays of use.
		// So is he when the blows have driven him far off, where nobody would go on throwing.
		if (y.Far(id) < apart * 0.6f || y.Far(id) > apart * 1.4f) { f.pos = {apart, 0.f, 0.f}; f.vel = {}; y.d.hero.pos = {}; }
	}
	const float took = y.d.Now() - from;
	t.hurt = (whole - y.Of(id).hp) * kMinute / took;
	for (const Event& e : y.log) { t.shots += e.type == Ev::Loose ? 1 : 0; t.posture += e.type == Ev::GuardBreak ? 1.f : 0.f; }
	t.offs = y.Offs();
	y.d.things = nullptr;
	return t;
}
/** What the makers add for rarity is not the weapon's own doing. */
float Worth(Weapon w) { return CoreIndex(w) < 0 ? 1.f + 0.05f * static_cast<float>(GetArm(w).rarity) : 1.f; }

void Even()
{
	std::map<std::string, std::vector<Weapon>> families;
	for (int i = kBosses + 1; i < kWeapons; ++i) { const Weapon w = static_cast<Weapon>(i); if (IsRanged(w)) { families[GetArm(w).family].push_back(w); } }
	const std::vector<Weapon> mine = OnShelf(Shelf::Ranged);
	std::map<std::string, std::array<float, kPartners>> light;
	for (const auto& fam : families)
	{
		if (std::none_of(fam.second.begin(), fam.second.end(), [&](Weapon w) { return std::find(mine.begin(), mine.end(), w) != mine.end(); })) { continue; }
		std::vector<std::array<Tally, kPartners>> all;
		float mean[kPartners] = {};
		for (const Weapon w : fam.second)
		{
			std::array<Tally, kPartners> row;
			for (int p = 0; p < kPartners; ++p) { row[static_cast<size_t>(p)] = Minute(w, static_cast<Partner>(p), Knows(w)); mean[p] += row[static_cast<size_t>(p)].hurt / Worth(w) / static_cast<float>(fam.second.size()); }
			all.push_back(row);
		}
		for (int p = 0; p < kPartners; ++p) { light[fam.first][static_cast<size_t>(p)] = mean[p]; }
		std::printf("  %-16s a minute costs a guard %.0f, an elite %.0f, a guardian %.0f\n", fam.first.c_str(), static_cast<double>(mean[0]), static_cast<double>(mean[1]), static_cast<double>(mean[2]));
		for (size_t i = 0; i < all.size(); ++i)
		{
			const Weapon w = fam.second[i];
			float k[kPartners], sum = 0.f; int offs = 0;
			for (int p = 0; p < kPartners; ++p) { const Tally& t = all[i][static_cast<size_t>(p)]; k[p] = t.hurt / Worth(w) / std::max(mean[p], 0.01f); sum += k[p] / static_cast<float>(kPartners); offs += t.offs; }
			std::printf("    %-18s %.2f %.2f %.2f, together %.2f; goes off %3d times, %3d shots at the guard, guard broken %.0f %.0f %.0f\n", GetArm(w).name, static_cast<double>(k[0]), static_cast<double>(k[1]), static_cast<double>(k[2]), static_cast<double>(sum), offs, all[i][0].shots, static_cast<double>(all[i][0].posture), static_cast<double>(all[i][1].posture), static_cast<double>(all[i][2].posture));
			if (fam.second.size() < 2) { continue; }
			for (int p = 0; p < kPartners; ++p) { CHECKM(k[p] >= 0.8f && k[p] <= 1.25f, "%s does %.3f to the %s of what its family does", GetArm(w).name, static_cast<double>(k[p]), kWho[p]); }
		}
	}
	// The only dart tube has no family to be even with. The sling is its neighbour: as light, as quiet and as quick.
	if (light.count("Dart tube") && light.count("Sling"))
	{
		for (int p = 0; p < kPartners; ++p) { const float k = light["Dart tube"][static_cast<size_t>(p)] / std::max(light["Sling"][static_cast<size_t>(p)], 1.f); CHECKM(k > 0.75f && k < 1.25f, "a dart tube does %.2f to the %s of what a sling does", static_cast<double>(k), kWho[p]); }
	}
}
} // namespace

int main()
{
	Even();
	return Done("arms_even");
}
