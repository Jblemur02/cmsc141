// Bows, crossbows, muskets and thrown weapons: the pull, the flight, the reload, the quiet hit, the eight signatures and the soldiers who shoot back.
#include "check.h"
#include "sim.h"
#include "ab/RangedSign.h"
using namespace ab;

namespace
{
/** Ren with one ranged weapon in her hands, and an eye that can be pointed at things. */
struct Range : Bench
{
	Vec3 mark;
	bool track = false;
	explicit Range(Weapon w, int ammo = 20)
	{
		d.Reset(11); d.Bind(&book, &world);
		d.hero.slots[0] = Weapon::Refrain; d.hero.slots[1] = Weapon::TollGlaive;
		d.hero.ranged = w; d.hero.drawn = true;
		for (int& n : d.bag.count) { n = ammo; }
		d.hero.hp = 100.f;
	}
	void Look(const Vec3& at)
	{
		mark = at; track = true;
		for (int i = 0; i < 3; ++i)
		{
			const Vec3 eye = d.hero.pos + Vec3(0.f, 0.f, in.mounted ? 232.f : in.crouched ? 92.f : 140.f) + YawRight(in.aimYaw) * (d.bag.left ? -14.f : 14.f) + YawDir(in.aimYaw) * 52.f;
			const Vec3 to = at - eye;
			in.aimYaw = DirYaw(to); in.aimPitch = std::atan2(to.z, Len2D(to)) / kDeg;
		}
	}
	void Look(int foe) { const Fighter* f = d.Find(foe); if (f) { Look(f->pos + Vec3(0.f, 0.f, f->height * 0.55f)); } }
	int Put(Foe k, float north, float east = 0.f, float yaw = 180.f, int encounter = 7, bool aware = false)
	{
		const int id = d.AddFoe(k, {north, east, 0.f}, yaw, encounter);
		d.Find(id)->aware = aware;
		return id;
	}
	float Hp(int id) { const Fighter* f = d.Find(id); return f ? f->hp : -1.f; }
	/** Holds the aim for `settle` seconds with the string pulled or the trigger untouched, then lets go or presses. */
	void Shoot(float settle = 0.f)
	{
		const RangedDef& r = GetRanged(d.hero.Current());
		in.aim = true;
		if (Pulls(r.style)) { in.loose = true; Run(r.raise + r.draw + 0.05f + settle); in.loose = false; Run(0.04f); }
		else { Run(r.raise + 0.05f + settle); in.loose = true; Run(0.04f); in.loose = false; Run(r.draw + 0.02f); }
	}
	int Ammunition() const { return d.quiver->Of(GetRanged(d.hero.Current()).ammo); }
	int Undone() const { return d.quiver->undone[static_cast<int>(d.hero.Current())]; }
	int Saw(Ev e, int b = -99) const { int n = 0; for (const Event& x : log) { n += x.type == e && (b == -99 || x.b == b) ? 1 : 0; } return n; }
};

/** Seconds until a foe loses health, or -1. */
float Until(Range& r, int id, float most)
{
	const float hp = r.Hp(id);
	for (float t = 0.f; t < most; t += 1.f / 120.f) { r.Tick(1.f / 120.f); if (r.Hp(id) < hp) { return t; } }
	return -1.f;
}

void Tables()
{
	int ranged = 0, core = 0;
	bool styles[kStyles] = {};
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		const RangedDef& d = GetRanged(w);
		CHECKM(IsRanged(w) == (KinOf(w) == Weapon::HushBow), "%s", GetWeapon(w).name);
		if (!IsRanged(w)) { CHECK(FitsSlot(0, w) && FitsSlot(1, w) && !FitsSlot(2, w)); continue; }
		++ranged; core += CoreIndex(w) >= 0 ? 1 : 0; styles[static_cast<int>(d.style)] = true;
		CHECKM(d.damage > 0.f && d.speed > 1000.f && d.raise > 0.f && d.control > 0.f && d.control < 1.f && d.stages <= 4, "%s", GetWeapon(w).name);
		CHECKM((d.ammo == Ammo::None) == (d.style == Style::Chakram), "%s", GetWeapon(w).name);
		CHECKM(FitsSlot(2, w) && FitsSlot(0, w) == IsTrophy(w), "%s", GetWeapon(w).name);
	}
	CHECK(ranged == 44 && core == kCoreRanged);
	for (int s = 1; s < kStyles; ++s) { CHECKM(styles[s], "%s", StyleName(static_cast<Style>(s))); }
}

void Pull()
{
	// A full pull takes the time the table says, hits harder and flies faster than a snatched one.
	float took[3];
	int k = 0;
	for (const Weapon w : {Weapon::StreetShortbow, Weapon::HushBow, Weapon::YewLongbow})
	{
		Range r(w);
		const int id = r.Put(Foe::Bulwark, 900.f, 0.f, 0.f, 7, true);
		r.d.Find(id)->act = Act::Dormant;
		r.Look(Vec3(900.f, 0.f, 120.f));
		r.in.aim = r.in.loose = true;
		float t = 0.f;
		while (r.d.hero.aim.pull < 1.f && t < 4.f) { r.Tick(1.f / 120.f); t += 1.f / 120.f; }
		took[k++] = t;
	}
	std::printf("  full pull: shortbow %.2f s, bow %.2f s, longbow %.2f s\n", took[0], took[1], took[2]);
	CHECK(took[0] < 0.65f && took[1] > took[0] + 0.1f && took[2] > took[1] + 0.3f && took[2] < 1.6f);

	const auto Hit = [](float hold, float still) {
		Range r(Weapon::YewLongbow);
		const int id = r.Put(Foe::Halberdier, 1200.f, 0.f, 180.f, 7, true);
		Fighter* f = r.d.Find(id); f->maxHp = f->hp = 1000.f; f->guard = f->maxGuard = 1000.f; f->act = Act::Reel; f->hold = 60.f;
		r.Look(id); r.in.aim = true; r.Run(0.4f); r.in.loose = true; r.Run(hold); r.Run(still); r.in.loose = false; r.Run(1.f);
		return 1000.f - r.Hp(id);
	};
	const float snatched = Hit(0.45f, 0.f), full = Hit(1.15f, 0.f), steady = Hit(1.15f, 1.2f);
	std::printf("  longbow at 12 m: snatched %.0f, full %.0f, full and steady %.0f\n", snatched, full, steady);
	CHECK(snatched > 5.f && full > snatched * 1.3f && steady > full * 1.15f);
}

void Flight()
{
	// Travel time follows the distance. The arrow drops, but the reticle has allowed for it as far as the bow is sighted.
	const auto At = [](Weapon w, float north) {
		Range r(w);
		const int id = r.Put(Foe::Halberdier, north, 0.f, 180.f, 7, true);
		Fighter* f = r.d.Find(id); f->maxHp = f->hp = 1000.f; f->act = Act::Reel; f->hold = 60.f;
		r.Look(id);
		const RangedDef& d = GetRanged(w);
		r.in.aim = r.in.loose = true;
		r.Run(d.raise + d.draw + 1.6f);
		r.in.loose = false;
		if (!Pulls(d.style)) { r.Run(0.05f); r.in.loose = true; }
		return Until(r, id, 4.f);
	};
	const float near_ = At(Weapon::StreetShortbow, 1000.f), far = At(Weapon::StreetShortbow, 3000.f), lost = At(Weapon::StreetShortbow, 6500.f), yew = At(Weapon::YewLongbow, 6500.f);
	std::printf("  shortbow: 10 m in %.2f s, 30 m in %.2f s, 65 m %.2f; longbow 65 m in %.2f s\n", near_, far, lost, yew);
	CHECK(near_ > 0.15f && near_ < 0.35f && far > near_ * 2.2f && lost < 0.f && yew > 0.8f);
}

void Cover()
{
	// A wall between them keeps the man whole, the reticle says so first, and the arrow waits in the wall.
	Range r(Weapon::StreetShortbow, 10);
	r.d.hero.ranged = Weapon::StreetShortbow;
	const int id = r.Put(Foe::Watchman, 1500.f, 0.f, 180.f, 7, true);
	r.d.Find(id)->act = Act::Reel; r.d.Find(id)->hold = 60.f;
	r.Look(id); r.in.aim = r.in.loose = true; r.Run(1.f);
	CHECK(r.d.foresight.fate == Fate::Hit && r.d.foresight.foe == id);
	r.world.boxes.push_back({{800.f, -300.f, 0.f}, {900.f, 300.f, 300.f}});
	r.Run(0.1f);
	CHECK(r.d.foresight.fate == Fate::Cover && r.d.foresight.foe == id && r.d.foresight.land.x < 801.f);
	r.in.loose = false; r.Run(0.6f); r.in.aim = false; r.Run(0.3f);
	CHECK(r.Hp(id) == 95.f && r.Saw(Ev::Stick, 0) == 1 && r.d.lodged.size() == 1 && r.Ammunition() == 9);
	// She walks to it and takes it back. Once.
	CHECK(std::fabs(r.d.lodged[0].pos.x - 800.f) < 8.f);
	r.d.hero.pos = {600.f, 0.f, 0.f}; r.Run(0.3f);
	CHECK(r.Ammunition() == 9);
	r.d.hero.pos = {730.f, 0.f, 0.f}; r.Run(0.3f);
	CHECK(r.Ammunition() == 10 && r.d.lodged.empty() && r.Saw(Ev::Pick) == 1);
	r.Run(1.f);
	CHECK(r.Ammunition() == 10);

	// Bought shot is gone for good, and so is anything that carried fire.
	Range m(Weapon::GateMusket, 5);
	m.world.boxes.push_back({{800.f, -300.f, 0.f}, {900.f, 300.f, 300.f}});
	m.Look(Vec3(800.f, 0.f, 120.f)); m.Shoot(); m.Run(0.5f);
	CHECK(m.Saw(Ev::Stick, 3) == 1 && m.d.lodged.empty() && m.Ammunition() == 4);
	Range f(Weapon::StreetShortbow, 5);
	f.world.boxes.push_back({{800.f, -300.f, 0.f}, {900.f, 300.f, 300.f}});
	f.d.hero.element = Element::Fire;
	f.Look(Vec3(800.f, 0.f, 120.f)); f.in.aim = true; f.Run(0.2f); f.in.cast = true; f.Shoot(); f.Run(0.5f);
	CHECK(f.Saw(Ev::Infuse) == 1 && f.Saw(Ev::Burst) == 1 && f.d.lodged.empty() && f.Ammunition() == 4);

	// Arrows in a body come back when the body is down, not before.
	Range b(Weapon::YewLongbow, 10);
	const int man = b.Put(Foe::Watchman, 1200.f, 0.f, 180.f, 7, true);
	b.d.Find(man)->act = Act::Reel; b.d.Find(man)->hold = 60.f;
	b.Look(man); b.Shoot(); b.Run(0.5f); b.in.aim = false;
	CHECK(b.Saw(Ev::Stick, 1) == 1 && b.d.lodged.size() == 1 && b.d.lodged[0].foe == man);
	b.d.hero.pos = {1110.f, 0.f, 0.f}; b.Run(0.5f);
	CHECK(b.Ammunition() == 9 && b.d.lodged.size() == 1);
	b.d.hero.pos = {0.f, 0.f, 0.f}; b.Look(man); b.d.Find(man)->hp = 5.f; b.Shoot(); b.Run(0.8f); b.in.aim = false;
	CHECK(!b.d.Find(man)->Alive() && b.d.lodged.size() == 2);
	b.d.hero.pos = b.d.Find(man)->pos + Vec3(-70.f, 0.f, 0.f); b.Run(0.4f);
	CHECK(b.Ammunition() == 10 && b.d.lodged.empty());
}

void Reload()
{
	// One shot, then every stage of the reload. Swapping, dodging and lowering keep the finished stages and give nothing for free.
	Range r(Weapon::GateMusket, 6);
	const RangedDef& d = GetRanged(Weapon::GateMusket);
	r.Look(Vec3(3000.f, 0.f, 140.f));
	CHECK(r.d.Loaded(Weapon::GateMusket));
	r.Shoot();
	CHECK(r.Saw(Ev::Report, 1) == 1 && r.Undone() == 4 && r.Ammunition() == 5 && !r.d.Loaded(Weapon::GateMusket));
	r.in.reload = true;
	float whole = 0.f;
	while (r.Undone() > 0 && whole < 9.f) { r.Tick(1.f / 120.f); whole += 1.f / 120.f; }
	const float want = d.stage[0] + d.stage[1] + d.stage[2] + d.stage[3];
	std::printf("  gate musket loads in %.2f s\n", whole);
	CHECK(std::fabs(whole - want) < 0.08f && r.d.hero.act == Act::Aim && r.Ammunition() == 5);

	r.Shoot(); r.in.reload = true; r.Run(d.stage[0] + d.stage[1] + 0.2f);
	CHECK(r.d.hero.act == Act::Reload && r.Undone() == 2);
	r.in.dodge = true; r.in.move = {0.f, 1.f, 0.f}; r.Tick();
	CHECK(r.d.hero.act == Act::Dodge && r.Undone() == 2);
	r.in.move = {}; r.in.aim = false; r.Run(1.f);
	CHECK(r.d.hero.act == Act::Free && r.Undone() == 2);
	// X puts it away, Z brings it back: still two stages to go, and the trigger only clicks and goes on loading.
	r.in.swap = true; r.Run(0.2f);
	CHECK(!r.d.hero.drawn && r.d.hero.Current() == Weapon::Refrain);
	r.Run(3.f); r.in.ranged = true; r.Run(0.2f);
	CHECK(r.d.hero.drawn && r.Undone() == 2);
	const int shots = r.Saw(Ev::Report);
	r.in.aim = true; r.Run(0.6f); r.in.loose = true; r.Run(0.05f); r.in.loose = false;
	CHECK(r.Saw(Ev::Report) == shots && r.Saw(Ev::Dry, 0) == 1 && r.d.hero.act == Act::Reload);
	float rest = 0.f;
	while (r.Undone() > 0 && rest < 9.f) { r.Tick(1.f / 120.f); rest += 1.f / 120.f; }
	CHECK(std::fabs(rest - d.stage[2] - d.stage[3]) < 0.12f);
	// A blow interrupts it as well, and gear can shorten it and hold it together.
	r.Shoot(); r.in.reload = true; r.Run(0.3f);
	const auto Blow = [](Range& b) { Strike s; s.damage = 10.f; s.reach = 300.f; b.d.Hit(s, b.d.hero.pos + Vec3(100.f, 0.f, 0.f), nullptr); };
	const float hp = r.d.hero.hp;
	Blow(r); r.Tick();
	const float lost = hp - r.d.hero.hp;
	CHECK(r.d.hero.act == Act::Stagger && r.Undone() == 4);
	r.Run(1.f); r.d.hero.mods.guard = 2.f; r.d.hero.mods.reload = 0.5f; r.in.reload = true; r.Run(0.1f);
	const float hp2 = r.d.hero.hp;
	Blow(r); r.Tick();
	CHECK(r.d.hero.act == Act::Reload && std::fabs((hp2 - r.d.hero.hp) * 2.f - lost) < 0.6f);
	float quick = 0.f;
	while (r.Undone() > 0 && quick < 9.f) { r.Tick(1.f / 120.f); quick += 1.f / 120.f; }
	CHECK(quick < want * 0.5f);
	// Nothing left: no reload, and a dry click.
	r.d.bag.Of(Ammo::Shot) = 0; r.d.bag.undone[static_cast<int>(Weapon::GateMusket)] = 4; r.in.aim = false; r.Run(0.5f); r.in.reload = true; r.Run(0.2f);
	CHECK(r.d.hero.act == Act::Free && r.Saw(Ev::Dry, 1) == 1);
}

void Quiet()
{
	// The table of what an unheard shot does: to a guard, too far away, to an elite, to plate in front and from behind.
	struct Case { Weapon w; Foe k; float north; float yaw; bool elite; bool aware; Fate fate; };
	const Case cases[] = {
		{Weapon::StreetShortbow, Foe::Watchman, 1500.f, 0.f, false, false, Fate::Quiet}, {Weapon::StreetShortbow, Foe::Watchman, 1500.f, 0.f, false, true, Fate::Hit},
		{Weapon::StreetShortbow, Foe::Watchman, 2600.f, 0.f, false, false, Fate::Hit}, {Weapon::YewLongbow, Foe::Watchman, 4000.f, 0.f, false, false, Fate::Quiet},
		{Weapon::StreetShortbow, Foe::Halberdier, 1200.f, 0.f, true, false, Fate::Hit}, {Weapon::StreetShortbow, Foe::Bulwark, 1200.f, 180.f, false, false, Fate::Turned},
		{Weapon::CourierKnives, Foe::Watchman, 900.f, 0.f, false, false, Fate::Quiet}, {Weapon::Minnow, Foe::Watchman, 1000.f, 0.f, false, false, Fate::Quiet},
		{Weapon::WatchCrossbow, Foe::Watchman, 2000.f, 0.f, false, false, Fate::Quiet}, {Weapon::GateMusket, Foe::Watchman, 2000.f, 0.f, false, false, Fate::Kill},
		{Weapon::GateMusket, Foe::Bulwark, 1000.f, 180.f, true, true, Fate::Hit}, {Weapon::PottersWheel, Foe::Watchman, 900.f, 0.f, false, false, Fate::Quiet}};
	for (const Case& c : cases)
	{
		Range r(c.w);
		const int id = r.Put(c.k, c.north, 0.f, c.yaw, 7, c.aware);
		Fighter* f = r.d.Find(id); f->elite = c.elite;
		f->beat = {f->pos}; f->faces = c.yaw; f->act = Act::Free; f->cool = 60.f;
		const float hp = f->hp;
		r.Look(id);
		if (c.aware) { f->act = Act::Reel; f->hold = 60.f; }
		const RangedDef& d = GetRanged(c.w);
		r.in.aim = true; r.in.loose = Pulls(d.style); r.Run(d.raise + d.draw + (c.north > 3000.f ? 1.2f : 0.08f)); r.Look(id); r.Tick();
		const Foresight said = r.d.foresight;
		CHECKM(said.fate == c.fate && said.foe == id, "%s on %s: %s", GetWeapon(c.w).name, GetFoe(c.k).name, FateText(said.fate));
		r.in.loose = !Pulls(d.style); r.Run(0.03f); r.in.loose = false; r.Run(1.1f);
		f = r.d.Find(id);
		const bool dead = !f->Alive();
		CHECKM(dead == (c.fate == Fate::Quiet || c.fate == Fate::Kill), "%s on %s", GetWeapon(c.w).name, GetFoe(c.k).name);
		CHECKM(c.fate != Fate::Quiet || (r.Saw(Ev::Slay) == 1 && r.Saw(Ev::Spotted) == 0 && f->keep && f->asleep == d.blunt && !r.d.InFight()), "%s", GetWeapon(c.w).name);
		CHECKM(c.fate == Fate::Quiet || r.Saw(Ev::Slay) == 0, "%s", GetWeapon(c.w).name);
		// What the reticle promised as a share of his health is what he lost.
		if (!dead) { CHECKM(std::fabs((hp - f->hp) - said.share * hp) < hp * 0.03f, "%s on %s: said %.0f, took %.0f", GetWeapon(c.w).name, GetFoe(c.k).name, said.share * hp, hp - f->hp); }
		if (c.fate == Fate::Turned) { CHECK(said.why[0] == 'P' && r.d.lodged.size() == 1 && r.d.lodged[0].foe < 0 && r.d.lodged[0].pos.z < 10.f); }
	}

	// A miss beside a guard brings him over to look. So does a friend who falls where he can see it.
	const auto Doubt = [](bool shoot, bool body) {
		Range r(Weapon::StreetShortbow);
		r.world.boxes.push_back({{1200.f, 200.f, 0.f}, {1240.f, 500.f, 300.f}});
		const int a = r.Put(Foe::Watchman, 1500.f, -100.f, 0.f), b = r.Put(Foe::Watchman, 900.f, -100.f, 0.f);
		for (const int id : {a, b}) { Fighter* f = r.d.Find(id); f->beat = {f->pos}; f->faces = 0.f; }
		r.in.seen = 0.f;
		if (body) { r.Look(a); } else { r.Look(Vec3(1200.f, 350.f, 120.f)); }
		if (shoot) { r.Shoot(); }
		r.in.aim = false;
		r.Run(2.6f);
		const Fighter* f = r.d.Find(b);
		CHECK(!f->aware);
		return f->mind != Mind::Calm;
	};
	CHECK(!Doubt(false, false));
	CHECK(Doubt(true, false));
	CHECK(Doubt(true, true));
}

void Signatures()
{
	// Street Shortbow: at a full gallop it draws as fast as on foot, and the first arrow after the start of the gallop is steady.
	const auto Gallop = [](Weapon w, float since, float* spread) {
		Range r(w);
		r.in.mounted = true; r.in.pace = 600.f; r.Look(Vec3(4000.f, 0.f, 150.f)); r.Run(0.5f);
		r.in.pace = 1800.f; r.Run(since);
		r.in.aim = r.in.loose = true;
		float t = 0.f;
		while (r.d.hero.aim.pull < 1.f && t < 3.f) { r.Tick(1.f / 120.f); t += 1.f / 120.f; }
		r.Run(0.1f);
		*spread = r.d.hero.aim.spread;
		return t;
	};
	float first = 0.f, late = 0.f, plain = 0.f, foot = 0.f;
	const float a = Gallop(Weapon::StreetShortbow, 0.2f, &first), b = Gallop(Weapon::StreetShortbow, 4.f, &late), c = Gallop(Weapon::Kingfisher, 0.2f, &plain);
	{ Range r(Weapon::StreetShortbow); r.Look(Vec3(4000.f, 0.f, 150.f)); r.in.aim = r.in.loose = true; r.in.move = {1.f, 0.f, 0.f}; r.Run(0.7f); foot = r.d.hero.aim.spread; }
	std::printf("  at a gallop: street shortbow %.2f s and %.2f deg first, %.2f deg later; another shortbow %.2f s and %.2f deg (walking %.2f deg)\n", a, first, late, c, plain, foot);
	CHECK(std::fabs(a - b) < 0.02f && c > a * 1.25f && first < 0.4f && late > 2.f && plain > 2.f);

	// Yew Longbow: planted, it goes through one screen. A step, a second screen or a wall stops it. Other longbows stop at the screen.
	const auto Screen = [](Weapon w, float walk, int screens, float thick) {
		Range r(w);
		const int id = r.Put(Foe::Halberdier, 1600.f, 0.f, 180.f, 7, true);
		Fighter* f = r.d.Find(id); f->act = Act::Reel; f->hold = 60.f; f->maxHp = f->hp = 500.f;
		for (int i = 0; i < screens; ++i) { r.world.boxes.push_back({{800.f + 200.f * static_cast<float>(i), -200.f, 0.f}, {800.f + 200.f * static_cast<float>(i) + thick, 200.f, 300.f}}); }
		r.Look(id); r.in.aim = r.in.loose = true; r.Run(2.6f);
		if (walk > 0.f) { r.in.move = {0.f, walk, 0.f}; r.Tick(); r.Look(id); }
		r.Tick();
		const bool said = r.d.foresight.fate == Fate::Hit;
		r.in.loose = false; r.Run(1.f);
		const bool hit = r.Hp(id) < 500.f;
		CHECK(said == hit && (!hit || screens == 0 || r.Saw(Ev::Stick, 2) == 1));
		return hit;
	};
	CHECK(Screen(Weapon::YewLongbow, 0.f, 0, 4.f) && Screen(Weapon::YewLongbow, 0.f, 1, 4.f));
	CHECK(!Screen(Weapon::YewLongbow, 0.5f, 1, 4.f) && !Screen(Weapon::YewLongbow, 0.f, 2, 4.f) && !Screen(Weapon::YewLongbow, 0.f, 1, 80.f) && !Screen(Weapon::Updraft, 0.f, 1, 4.f));

	// Watch Crossbow: the bolt stays seated through a roll to the side and the aim is back at once. Backwards it falls out, and so does any other bolt.
	const auto Roll = [](Weapon w, const Vec3& way, float* back) {
		Range r(w);
		r.Look(Vec3(3000.f, 0.f, 140.f)); r.in.aim = true; r.Run(0.8f);
		r.in.dodge = true; r.in.move = way; r.Tick(); r.in.move = {};
		CHECK(r.d.hero.act == Act::Dodge);
		float t = 0.f;
		while (!(r.d.hero.act == Act::Aim && r.d.hero.aim.raise >= 1.f) && t < 2.f) { r.Tick(1.f / 120.f); t += 1.f / 120.f; }
		*back = t;
		return r.Undone();
	};
	float quick = 0.f, slow = 0.f, other = 0.f;
	CHECK(Roll(Weapon::WatchCrossbow, {0.f, 1.f, 0.f}, &quick) == 0 && Roll(Weapon::WatchCrossbow, {-1.f, 0.f, 0.f}, &slow) == 1 && Roll(Weapon::Oasis, {0.f, 1.f, 0.f}, &other) == 1);
	std::printf("  aim after a roll: watch crossbow %.2f s, backwards %.2f s, another crossbow %.2f s\n", quick, slow, other);
	CHECK(quick < 0.30f && slow > quick + 0.15f && other > quick + 0.15f);

	// Courier Knives: after a quiet hit it is enough to pass him at two and a half metres. After a loud one, or with other knives, it is not.
	const auto Pass = [](Weapon w, bool aware) {
		Range r(w, 4);
		const int id = r.Put(Foe::Watchman, 900.f, 0.f, 0.f, 7, aware);
		Fighter* f = r.d.Find(id); f->beat = {f->pos}; if (aware) { f->act = Act::Reel; f->hold = 60.f; f->hp = 5.f; }
		r.Look(id); r.Shoot(); r.Run(0.8f); r.in.aim = false;
		CHECK(!r.d.Find(id)->Alive() && r.Ammunition() == 3);
		r.d.hero.pos = r.d.Find(id)->pos + Vec3(0.f, 240.f, 0.f); r.Run(0.3f);
		return r.Ammunition();
	};
	CHECK(Pass(Weapon::CourierKnives, false) == 4 && Pass(Weapon::CourierKnives, true) == 3 && Pass(Weapon::PaperCrane, false) == 3);

	// Shepherd's Sling: R changes the stone in the middle of the whirl. Another sling needs a moment with both hands.
	{
		Range r(Weapon::ShepherdsSling);
		r.Look(Vec3(1500.f, 0.f, 60.f)); r.in.aim = r.in.loose = true; r.Run(0.4f);
		const float pull = r.d.hero.aim.pull;
		r.in.reload = true; r.Tick();
		CHECK(r.d.bag.lure && r.d.hero.act == Act::Aim && r.d.hero.aim.pull >= pull);
		r.Run(0.4f); CHECK(r.d.foresight.fate == Fate::Lure);
		r.in.loose = false; r.Run(1.f);
		CHECK(r.Saw(Ev::Clack) == 1);
		Range s(Weapon::NestThief);
		s.Look(Vec3(1500.f, 0.f, 60.f)); s.in.aim = true; s.Run(0.3f); s.in.reload = true; s.Run(0.4f);
		CHECK(!s.d.bag.lure && s.d.hero.act == Act::Reload);
		s.Run(0.8f); CHECK(s.d.bag.lure);
	}
	// The lure turns a guard's head and leaves him whole. The stone staggers him, but not a man in plate.
	{
		const auto Stone = [](Foe k, bool lure) {
			Range r(Weapon::ShepherdsSling);
			r.d.bag.lure = lure; r.in.seen = 0.f;
			const int id = r.Put(k, 1200.f, 0.f, 180.f);
			Fighter* f = r.d.Find(id); f->beat = {f->pos}; f->faces = 180.f;
			if (!lure) { f->aware = true; f->cool = 60.f; r.in.seen = 1.f; }
			if (lure) { r.Look(Vec3(1500.f, 700.f, 0.f)); } else { r.Look(id); }
			r.Shoot(0.6f); r.Run(0.5f);
			f = r.d.Find(id);
			CHECK(!lure || (f->hp == f->maxHp && f->mind == Mind::Curious && f->lead.y > 400.f && !f->aware));
			return f->act;
		};
		Stone(Foe::Watchman, true);
		CHECK(Stone(Foe::Watchman, false) == Act::Stagger && Stone(Foe::Bulwark, false) != Act::Stagger);
	}

	// Road Carbine: in the saddle the reticle swings wide, and reining in closes it at once. No other musket can be used up there.
	{
		Range r(Weapon::RoadCarbine);
		r.in.mounted = true; r.in.pace = 1500.f; r.Look(Vec3(4000.f, 0.f, 150.f)); r.in.aim = true; r.Run(1.5f);
		const float wide = r.d.hero.aim.spread;
		r.in.braking = true; r.in.pace = 900.f; r.Tick(); r.Tick();
		const float tight = r.d.hero.aim.spread;
		r.in.braking = false; r.in.pace = 1500.f; r.Run(2.5f);
		std::printf("  road carbine in the saddle: %.2f deg, braking %.2f deg, riding on %.2f deg\n", wide, tight, r.d.hero.aim.spread);
		CHECK(wide > 3.f && tight < wide * 0.4f && r.d.hero.aim.spread > 3.f);
		r.in.loose = true; r.Run(0.1f); CHECK(r.Saw(Ev::Report) == 1);
		r.in.loose = r.in.aim = false; r.in.reload = true; r.Run(3.5f); CHECK(r.Undone() == 0);
		Range g(Weapon::GateMusket);
		g.in.mounted = true; g.in.pace = 0.f; g.in.aim = true; g.Run(1.f);
		CHECK(g.d.hero.act == Act::Free && g.Saw(Ev::Deny) == 1);
	}

	// Gate Musket: only a steady shot carries the extra weight against a guard.
	const auto Weight = [](Weapon w, float settle) {
		Range r(w);
		const int id = r.Put(Foe::Bulwark, 900.f, 0.f, 180.f, 7, true);
		Fighter* f = r.d.Find(id); f->act = Act::Reel; f->hold = 60.f; f->maxGuard = f->guard = 1000.f; f->maxHp = f->hp = 1000.f;
		r.Look(id); r.Shoot(settle); r.Run(0.05f);
		return 1000.f - r.d.Find(id)->guard;
	};
	const float hasty = Weight(Weapon::GateMusket, 0.f), calm = Weight(Weapon::GateMusket, 1.4f), bell = Weight(Weapon::RainBell, 1.4f);
	std::printf("  guard damage: gate musket %.0f, steady %.0f; rain bell %.0f\n", hasty, calm, bell);
	CHECK(calm > hasty * 2.f && calm > bell * 2.f);

	// Rain Bell: one charge, one second impact, and nothing more from it.
	{
		const auto Ring = [](int charges, bool arm, int* left) {
			Range r(Weapon::RainBell);
			r.d.hero.charges = charges;
			const int id = r.Put(Foe::Bulwark, 900.f, 0.f, 180.f, 7, true);
			Fighter* f = r.d.Find(id); f->act = Act::Reel; f->hold = 60.f; f->maxGuard = f->guard = 1000.f; f->maxHp = f->hp = 1000.f;
			r.Look(id); r.in.aim = true; r.Run(0.5f); r.in.echo = arm; r.Run(0.1f);
			r.Shoot(); r.Run(0.1f);
			const float once = r.Hp(id);
			r.Run(0.7f);
			const float twice = r.Hp(id);
			CHECK(once < 1000.f && r.Saw(Ev::EchoHit) == (twice < once ? 1 : 0));
			r.Run(2.f);
			CHECK(r.Hp(id) == twice);
			*left = r.d.hero.charges;
			return once - twice;
		};
		int left = 0;
		const float more = Ring(2, true, &left);
		CHECK(more > 30.f && left == 1);
		CHECK(Ring(2, false, &left) == 0.f && left == 2);
		CHECK(Ring(0, true, &left) == 0.f && left == 0);
	}
}
} // namespace

int main()
{
	Tables();
	Pull();
	Flight();
	Cover();
	Reload();
	Quiet();
	Signatures();
	return Done("ranged");
}
