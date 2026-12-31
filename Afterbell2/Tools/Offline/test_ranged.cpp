// Bows, crossbows, muskets and thrown weapons: the pull, the flight, the reload, the quiet hit, the eight signatures and the soldiers who shoot back.
#include "arms.h"
#include "ab/Json.h"
#include "ab/Progress.h"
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
		d.Reset(11); d.Bind(&book, &world); reins = false;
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
	/** The same, following a man who walks. */
	void Follow(int id, float settle)
	{
		const RangedDef& r = GetRanged(d.hero.Current());
		in.aim = true; in.loose = Pulls(r.style);
		for (float t = 0.f; t < r.raise + r.draw + settle; t += 1.f / 60.f) { const Fighter* f = d.Find(id); if (f) { Look(f->pos + f->vel * (Dist(f->pos, d.hero.pos) / r.speed) + Vec3(0.f, 0.f, f->height * 0.55f)); } Tick(); }
		in.loose = !in.loose; Run(0.04f); in.loose = false;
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

void CoverAsked()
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
	// The body goes and the arrows lie on the ground where it was.
	{ Range l(Weapon::YewLongbow, 10); const int gone = l.Put(Foe::Watchman, 1200.f, 0.f, 180.f, 7, true); l.d.Find(gone)->act = Act::Reel; l.d.Find(gone)->hold = 60.f; l.Look(gone); l.Shoot(); l.Run(0.5f); CHECK(l.d.lodged.size() == 1 && l.d.lodged[0].pos.z > 60.f); l.d.ClearFoes(); l.Run(0.2f); CHECK(l.d.lodged.size() == 1 && l.d.lodged[0].pos.z < 10.f); }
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
	CHECK(!Screen(Weapon::YewLongbow, 0.5f, 1, 4.f) && !Screen(Weapon::YewLongbow, 0.f, 2, 4.f) && !Screen(Weapon::YewLongbow, 0.f, 1, 80.f) && !Screen(Weapon::CinderKite, 0.f, 1, 4.f));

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

void Thrown()
{
	// Knives: a second and a third follow faster than the first. A disc hits on both ways and cannot be thrown again before it is back.
	Range k(Weapon::CourierKnives, 6);
	k.Look(Vec3(1500.f, 0.f, 60.f)); k.in.aim = true; k.Run(0.3f);
	std::vector<float> at;
	float t = 0.f;
	for (int i = 0; i < 1200 && at.size() < 4; ++i)
	{
		const int n = k.Saw(Ev::Loose);
		k.in.loose = i % 8 < 4;
		k.Tick(1.f / 120.f); t += 1.f / 120.f;
		if (k.Saw(Ev::Loose) > n) { at.push_back(t); }
	}
	CHECK(at.size() == 4);
	if (at.size() == 4) { std::printf("  knives follow after %.2f, %.2f and %.2f s\n", at[1] - at[0], at[2] - at[1], at[3] - at[2]); CHECK(at[2] - at[1] < (at[1] - at[0]) * 0.95f && at[3] - at[2] < (at[2] - at[1]) * 0.95f && at[1] - at[0] < 0.6f); }
	CHECK(k.Ammunition() == 2);

	Range c(Weapon::PottersWheel);
	const int id = c.Put(Foe::Halberdier, 800.f, 0.f, 180.f, 7, true);
	Fighter* f = c.d.Find(id); f->act = Act::Reel; f->hold = 60.f; f->maxHp = f->hp = 500.f;
	c.Look(id); c.Shoot(0.4f);
	CHECK(c.Saw(Ev::Loose) == 1);
	c.in.loose = true; c.Run(0.1f); c.in.loose = false; c.Run(0.2f);
	CHECK(c.Saw(Ev::Loose) == 1 && c.Saw(Ev::Dry) == 1);
	const float one = c.Hp(id);
	c.Run(1.9f);
	CHECKM(one < 500.f && c.Hp(id) < one && c.d.shots.empty() && c.Saw(Ev::Pick) == 1, "%.0f %.0f %d %d", one, c.Hp(id), static_cast<int>(c.d.shots.size()), c.Saw(Ev::Pick));
	c.Shoot(); CHECK(c.Saw(Ev::Loose) == 2);
}

void Elements()
{
	// One flight carries one effect. Lightning jumps, once to each, and further in the rain. The next arrow is plain again.
	const auto Storm = [](bool rain, int* bolts) {
		Range r(Weapon::StreetShortbow);
		r.d.raining = rain; r.d.hero.element = Element::Lightning;
		int ids[5];
		for (int i = 0; i < 5; ++i) { ids[i] = r.Put(Foe::Halberdier, 1200.f + 120.f * static_cast<float>(i), i % 2 ? 260.f : -20.f, 180.f, 7, true); Fighter* f = r.d.Find(ids[i]); f->act = Act::Reel; f->hold = 60.f; f->maxHp = f->hp = 500.f; f->maxGuard = f->guard = 900.f; }
		r.Look(ids[0]); r.in.aim = true; r.Run(0.2f); r.in.cast = true; r.Shoot(0.3f); r.Run(0.5f);
		int hurt = 0;
		for (const int id : ids) { hurt += r.Hp(id) < 500.f ? 1 : 0; }
		*bolts = r.Saw(Ev::Bolt, ids[1]) + r.Saw(Ev::Bolt, ids[2]) + r.Saw(Ev::Bolt, ids[3]) + r.Saw(Ev::Bolt, ids[4]);
		CHECK(*bolts == hurt - 1);
		const float before = r.Hp(ids[1]) + r.Hp(ids[2]) + r.Hp(ids[3]);
		const int cast = r.Saw(Ev::Infuse);
		r.in.cast = true; r.Tick();     // still cooling
		CHECK(r.Saw(Ev::Infuse) == cast && r.Saw(Ev::Deny) == 1);
		r.Look(ids[0]); r.Shoot(0.3f); r.Run(0.4f);
		CHECK(r.Hp(ids[1]) + r.Hp(ids[2]) + r.Hp(ids[3]) == before);
		return hurt;
	};
	int dry = 0, wet = 0;
	CHECK(Storm(false, &dry) == 2 && Storm(true, &wet) == 4);

	// Each of the others leaves its mark on the one it hits, and only there.
	for (int e = 1; e < kElements; ++e)
	{
		Range r(Weapon::WatchCrossbow);
		r.d.hero.element = static_cast<Element>(e);
		const int id = r.Put(Foe::Halberdier, 1200.f, 0.f, 180.f, 7, true), by = r.Put(Foe::Halberdier, 1200.f, 150.f, 180.f, 7, true);
		for (const int i : {id, by}) { Fighter* f = r.d.Find(i); f->act = Act::Reload; f->hold = 60.f; f->maxHp = f->hp = 500.f; f->maxGuard = f->guard = 900.f; }
		r.Look(id); r.in.aim = true; r.Run(0.2f); r.in.cast = true; r.Shoot(); r.Run(0.25f);
		const Fighter* f = r.d.Find(id);
		const Fighter* g = r.d.Find(by);
		bool mark = false;
		switch (static_cast<Element>(e))
		{
		case Element::Fire: mark = f->burn > 3.f; break;
		case Element::Frost: mark = f->chill > 3.f; break;
		case Element::Wind: mark = f->pos.x > 1240.f; break;
		case Element::Water: mark = f->wet > 5.f; break;
		case Element::Stone: mark = f->guard < 850.f; break;
		case Element::Wood: mark = f->act == Act::Reel; break;
		case Element::Light: mark = f->reveal > 5.f && f->mark > 4.f; break;
		default: break;
		}
		CHECKM(mark && f->hp < 500.f && g->hp == 500.f, "%s", GetElement(static_cast<Element>(e)).name);
	}
}

void Stances()
{
	// Q with the Hush Bow: a full pull falls as a volley where she looked. With any other bow every full shot has an echo that costs nothing.
	Range h(Weapon::HushBow, 9);
	h.d.hero.charges = 3; h.in.awaken = true; h.Run(0.6f);
	CHECK(h.d.hero.Awake(Weapon::HushBow));
	int ids[3];
	for (int i = 0; i < 3; ++i) { ids[i] = h.Put(Foe::Husk, 1500.f + 60.f * static_cast<float>(i), 90.f * static_cast<float>(i - 1), 180.f, 7, true); h.d.Find(ids[i])->act = Act::Reel; h.d.Find(ids[i])->hold = 60.f; }
	h.Look(ids[1]); h.Shoot(); h.Run(1.5f);
	int hurt = 0;
	for (const int id : ids) { const Fighter* f = h.d.Find(id); hurt += !f || f->hp < 45.f ? 1 : 0; }
	CHECK(h.Saw(Ev::Volley) == 1 && hurt == 3 && h.Ammunition() == 8);

	const auto Pair = [](bool awake) {
		Range r(Weapon::StreetShortbow, 9);
		if (awake) { r.d.hero.charges = 3; r.in.awaken = true; r.Run(0.6f); }
		const int id = r.Put(Foe::Halberdier, 1000.f, 0.f, 180.f, 7, true);
		Fighter* f = r.d.Find(id); f->act = Act::Reel; f->hold = 60.f; f->maxHp = f->hp = 500.f;
		r.Look(id); r.Shoot(); r.Run(0.8f);
		CHECK(r.Ammunition() == 8 && r.d.lodged.size() == 1);
		return 500.f - r.Hp(id);
	};
	const float one = Pair(false), two = Pair(true);
	std::printf("  shortbow %.0f, in the echo stance %.0f\n", one, two);
	CHECK(two > one * 1.3f && two < one * 1.8f);
}

void Soldiers()
{
	// He raises it where she can see it, fires, is heard far away, and then needs time.
	const auto Fight = [](bool dodge, bool strike) {
		struct Out { float raise = 0.f, lost = 0.f, load = 0.f; int shots = 0, evaded = 0; } o;
		Range r(Weapon::StreetShortbow);
		r.d.hero.drawn = false;
		const int id = r.Put(Foe::Musketeer, 1400.f, 0.f, 180.f, 7, true);
		r.d.Find(id)->cool = 0.1f;
		const int away = r.Put(Foe::Watchman, 1400.f, 3500.f, 90.f, 8);
		r.d.Find(away)->beat = {r.d.Find(away)->pos}; r.d.Find(away)->faces = 90.f;
		float t = 0.f, up = -1.f, shot = -1.f;
		bool jumped = false;
		for (; t < 9.f; t += 1.f / 120.f)
		{
			const int before = r.Saw(Ev::Report, 0);
			const Fighter* f = r.d.Find(id);
			if (up < 0.f && f->act == Act::Attack) { up = t; }
			if (dodge && !jumped && f->act == Act::Attack && f->t > 1.30f) { r.in.dodge = true; r.in.move = {0.f, 1.f, 0.f}; jumped = true; }
			r.Tick(1.f / 120.f);
			r.in.move = {};
			if (r.Saw(Ev::Report, 0) > before && shot < 0.f) { shot = t; o.raise = t - up; }
			f = r.d.Find(id);
			if (strike && f->act == Act::Reload && f->t > 1.5f) { Strike s; s.damage = 5.f; s.reach = 300.f; Shot x; x.hero = true; x.id = 999; x.serial = 77777u; x.pos = f->pos + Vec3(-200.f, 0.f, 90.f); x.vel = {4000.f, 0.f, 0.f}; x.damage = 5.f; r.d.shots.push_back(x); strike = false; }
			if (shot >= 0.f && f->act == Act::Reload && f->t > o.load) { o.load = f->t; }
			if (r.Saw(Ev::Report, 0) == 2) { break; }
			if (o.shots == 0 && shot >= 0.f && t > shot + 0.4f) { o.lost = 100.f - r.d.hero.hp; o.evaded = r.Saw(Ev::Dodged); o.shots = 1; }
		}
		CHECK(r.d.Find(away)->mind == Mind::Search || r.d.Find(away)->aware);
		o.shots = r.Saw(Ev::Report, 0);
		const float gap = t - shot;
		std::printf("  musketeer: %.2f s of warning, %.0f lost, %.2f s to the next shot\n", o.raise, o.lost, gap);
		o.load = gap;
		return o;
	};
	const auto plain = Fight(false, false), quick = Fight(true, false), hurt = Fight(false, true);
	CHECK(plain.raise > 1.2f && plain.lost > 15.f && plain.shots == 2 && plain.load > kFoeReload + 1.f);
	CHECK(quick.lost == 0.f && hurt.load > plain.load + 0.8f);

	// Rushed, he stops loading and swings the stock. A blow hurts him more while his hands are full.
	Range r(Weapon::StreetShortbow);
	r.d.hero.drawn = false;
	const int id = r.Put(Foe::Musketeer, 1000.f, 0.f, 180.f, 7, true);
	r.d.Find(id)->spent = true; r.d.Find(id)->cool = 0.f; r.Run(0.6f);
	CHECK(r.d.Find(id)->act == Act::Reload);
	r.d.hero.pos = r.d.Find(id)->pos + Vec3(-150.f, 0.f, 0.f); r.Run(0.5f);
	const Fighter* f = r.d.Find(id);
	CHECK(f->act == Act::Attack && f->mv && f->mv->clip == Clip::Punch && f->spent);
	const auto Cut = [](Act act) {
		Range x(Weapon::StreetShortbow);
		const int foe = x.Put(Foe::Musketeer, 900.f, 0.f, 180.f, 7, true);
		x.d.Find(foe)->act = act; x.d.Find(foe)->hold = 60.f; x.d.Find(foe)->hp = x.d.Find(foe)->maxHp = 500.f;
		x.Look(foe); x.in.aim = x.in.loose = true; x.Run(0.6f); x.in.loose = false; x.Run(0.4f);
		return 500.f - x.Hp(foe);
	};
	CHECK(std::fabs(Cut(Act::Reload) - Cut(Act::Reel) * kReloadHurt) < 0.5f);
}

void HeardFar()
{
	// Her own musket is heard through walls and by other camps. A bow is not. What she wears makes no difference to powder.
	const auto Fire = [](Weapon w, float away, bool wall, bool quietGear) {
		Range r(w);
		Wardrobe wear;
		if (quietGear) { for (int g = 0; g < kGearSlots; ++g) { wear.Grant(ArmorSet::NightHeron, static_cast<GearSlot>(g)); wear.Wear(ArmorSet::NightHeron, static_cast<GearSlot>(g)); } r.d.gear = &wear; }
		r.in.seen = 0.f;
		const int id = r.Put(Foe::Watchman, -away, 0.f, 180.f, 9);
		r.d.Find(id)->beat = {r.d.Find(id)->pos}; r.d.Find(id)->faces = 180.f;
		if (wall) { r.world.boxes.push_back({{-away + 500.f, -900.f, 0.f}, {-away + 600.f, 900.f, 900.f}}); }
		r.Look(Vec3(9000.f, 0.f, 900.f)); r.Shoot(); r.Run(1.f);
		r.d.gear = nullptr;
		return r.d.Find(id)->mind == Mind::Search;
	};
	CHECK(Fire(Weapon::GateMusket, 4500.f, false, false) && Fire(Weapon::GateMusket, 4500.f, false, true) && Fire(Weapon::GateMusket, 3500.f, true, true));
	CHECK(!Fire(Weapon::GateMusket, 6500.f, false, false) && !Fire(Weapon::YewLongbow, 1200.f, false, false) && Fire(Weapon::RoadCarbine, 3000.f, false, true));
}

void Trophy()
{
	// What the Hush Bow learned from its mastery belongs to the shot now: the second answer, and eight health for a quiet kill.
	const auto Fire = [](bool alternate, int choice, int* arrows)
	{
		Range r(Weapon::HushBow);
		const int w = static_cast<int>(Weapon::HushBow);
		r.d.hero.masteryDone[w] = alternate || choice > 0; r.d.hero.altFinisher[w] = alternate; r.d.hero.modifier[w] = choice;
		r.d.hero.hp = 50.f;
		const int id = r.Put(Foe::Husk, 1200.f, 0.f, 180.f, 7, true);
		Fighter* f = r.d.Find(id); f->act = Act::Reel; f->hold = 60.f; f->hp = 20.f;
		r.Look(id); r.in.aim = r.in.loose = true; r.Run(3.f); r.in.loose = false; r.Tick(); r.Tick();
		int n = 0; for (const Shot& s : r.d.shots) { n += s.hero ? 1 : 0; }
		*arrows = n;
		r.Run(1.2f);
		CHECK(r.Hp(id) <= 0.f);
		return r.d.hero.hp;
	};
	int one = 0, two = 0, other = 0;
	const float plain = Fire(false, 0, &one), second = Fire(true, 0, &two);
	float best = plain; for (int c = 1; c <= 2; ++c) { best = std::max(best, Fire(false, c, &other)); }
	std::printf("  hush bow: %d arrow, %d with the alternate shot. Health after a kill %.0f, with Soft Step %.0f\n", one, two, plain, best);
	CHECK(one == 1 && two == 2 && std::fabs(plain - 50.f) < 0.5f && std::fabs(second - 50.f) < 0.5f && std::fabs(best - 58.f) < 0.5f);
}

void Modifiers()
{
	// Everything that gear and skills may change later does what its name says.
	const auto Draw = [](float draw, float sway, float speed, float capacity, float* spread, float* flight) {
		Range r(Weapon::StreetShortbow, 5);
		r.d.hero.mods.draw = draw; r.d.hero.mods.sway = sway; r.d.hero.mods.speed = speed; r.d.hero.mods.capacity = capacity;
		const int id = r.Put(Foe::Bulwark, 2500.f, 0.f, 180.f, 7, true);
		r.d.Find(id)->act = Act::Reel; r.d.Find(id)->hold = 60.f;
		r.Look(id); r.in.aim = r.in.loose = true;
		float t = 0.f;
		while (r.d.hero.aim.pull < 1.f && t < 3.f) { r.Tick(1.f / 120.f); t += 1.f / 120.f; if (r.d.hero.aim.pull < 0.5f) { *spread = r.d.hero.aim.spread; } }
		r.Run(1.f); r.in.loose = false;
		*flight = Until(r, id, 3.f);
		CHECK(r.d.Room(Ammo::Arrow) == static_cast<int>(std::lround(24.f * capacity)) && r.d.Fill(Ammo::Arrow, 99) == r.d.Room(Ammo::Arrow) - 4);
		return t;
	};
	float s1 = 0.f, s2 = 0.f, f1 = 0.f, f2 = 0.f;
	const float a = Draw(1.f, 1.f, 1.f, 1.f, &s1, &f1), b = Draw(0.5f, 0.5f, 1.5f, 1.5f, &s2, &f2);
	CHECK(b < a - 0.18f && std::fabs(s2 * 2.f - s1) < 0.1f && f2 < f1 * 0.75f && f2 > 0.f);

	// Assistance draws a near miss onto the man, and only while it is switched on.
	const auto Near = [](float assist) {
		Range r(Weapon::HushBow);
		r.d.assist = assist;
		const int id = r.Put(Foe::Watchman, 2500.f, 0.f, 180.f, 7, true);
		r.d.Find(id)->act = Act::Reel; r.d.Find(id)->hold = 60.f;
		r.Look(Vec3(2500.f, 100.f, 100.f)); r.Shoot(1.6f); r.Run(0.7f);
		return r.Hp(id) < 95.f;
	};
	CHECK(!Near(0.f) && Near(1.f));
}

void Pouch()
{
	// Everything she carries, and every stage that is missing, comes back from a save exactly as it was.
	SkillGraph graph;
	std::string err;
	SkillBook b, c;
	CHECK(graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), err)); b.Bind(&graph); c.Bind(&graph);
	Progress p, q;
	CHECK(p.ranged == Weapon::Count && p.Grant(Weapon::GateMusket) && p.ranged == Weapon::GateMusket && p.Grant(Weapon::StreetShortbow) && p.ranged == Weapon::GateMusket);
	p.quiver.Of(Ammo::Shot) = 3; p.quiver.Of(Ammo::Arrow) = 17; p.quiver.undone[static_cast<int>(Weapon::GateMusket)] = 2; p.quiver.left = true; p.quiver.lure = true;
	const std::string text = EncodeSave(p, b);
	CHECKM(DecodeSave(text, q, c, err), "%s", err.c_str());
	CHECK(EncodeSave(q, c) == text && q.quiver.Of(Ammo::Shot) == 3 && q.quiver.undone[static_cast<int>(Weapon::GateMusket)] == 2 && q.quiver.left && q.quiver.lure && q.ranged == Weapon::GateMusket);

	// A trophy bow fits everywhere, and is never in two places. Other bows only fit the third slot.
	p.bosses = (1u << static_cast<int>(Boss::MuteChoir)) | 1u;
	CHECK(p.Equip(1, Weapon::HushBow) && p.slots[1] == Weapon::HushBow && p.ranged == Weapon::GateMusket);
	CHECK(p.Equip(2, Weapon::HushBow) && p.ranged == Weapon::HushBow && p.slots[1] == Weapon::Count && p.slots[0] == Weapon::Refrain);
	CHECK(p.Equip(0, Weapon::HushBow) && p.slots[0] == Weapon::HushBow && p.ranged == Weapon::Count);
	CHECK(!p.Equip(0, Weapon::StreetShortbow) && !p.Equip(2, Weapon::TollGlaive) && p.Equip(2, Weapon::StreetShortbow));
	CHECK(p.Equip(2, Weapon::HushBow) && p.ranged == Weapon::HushBow && p.slots[0] == Weapon::Refrain);

	// Older saves could carry any bow in the second slot.
	const std::string body = R"({"level":1,"arms":["yew_longbow"],"slots":["yew_longbow","refrain"]})";
	char head[64];
	std::snprintf(head, sizeof(head), "AFTERBELL-SAVE %d %08x\n", 4, Checksum(body));
	Progress old;
	CHECKM(DecodeSave(head + body, old, c, err), "%s", err.c_str());
	CHECK(old.ranged == Weapon::YewLongbow && old.slots[0] == Weapon::Refrain && old.slots[1] == Weapon::Count);
	CHECKM(old.quiver.Of(Ammo::Arrow) == GetAmmo(Ammo::Arrow).training && old.quiver.Of(Ammo::Shot) == 0, "%d arrows for an older save", old.quiver.Of(Ammo::Arrow));
	// An empty pouch in a newer save stays empty.
	q.quiver = Quiver(); q.ranged = Weapon::StreetShortbow;
	CHECK(DecodeSave(EncodeSave(q, c), old, b, err) && old.ranged == Weapon::StreetShortbow && old.quiver.Of(Ammo::Arrow) == 0);
}

void Trials()
{
	// The eight trials count what they say they count.
	const auto Best = [](const Range& r) { int n = 0; for (const Event& e : r.log) { if (e.type == Ev::Trial && e.a == static_cast<int>(r.d.hero.ranged)) { n = std::max(n, e.b); } } return n; };
	const auto Hold = [](Range& r, int id, float hp) { Fighter* f = r.d.Find(id); f->act = Act::Reel; f->hold = 600.f; f->hp = f->maxHp = hp; };
	{ Range r(Weapon::StreetShortbow); r.in.mounted = true; r.in.pace = 1700.f; const int id = r.Put(Foe::Halberdier, 900.f, 0.f, 180.f, 7, true); Hold(r, id, 900.f); r.Look(Vec3(900.f, 0.f, 110.f)); for (int i = 0; i < 9; ++i) { r.Look(Vec3(900.f, 0.f, 110.f)); r.Shoot(); r.Run(0.3f); } CHECKM(Best(r) >= 4, "shortbow %d", Best(r)); }
	{ Range r(Weapon::YewLongbow); const int id = r.Put(Foe::Husk, 4400.f, 0.f, 180.f, 7, true); Hold(r, id, 20.f); r.Look(id); r.Shoot(1.4f); r.Run(1.2f); CHECKM(Best(r) >= 40, "longbow %d", Best(r)); }
	{
		Range r(Weapon::WatchCrossbow); const int id = r.Put(Foe::Halberdier, 900.f, 0.f, 180.f, 7, true); Hold(r, id, 900.f);
		for (int i = 0; i < 3; ++i) { r.Look(id); r.in.aim = true; r.Run(0.5f); r.in.dodge = true; r.in.move = {0.f, i % 2 ? 1.f : -1.f, 0.f}; r.Tick(); r.in.move = {}; r.Run(0.5f); r.Look(id); r.Shoot(0.4f); r.Run(0.4f); r.in.reload = true; r.Run(1.6f); }
		CHECKM(Best(r) == 3, "crossbow %d", Best(r));
	}
	{
		Range r(Weapon::CourierKnives, 4); r.in.seen = 0.f;
		for (int i = 0; i < 3; ++i) { r.d.hero.pos = {}; const int id = r.Put(Foe::Watchman, 800.f, 400.f * static_cast<float>(i - 1), 0.f, 20 + i); r.d.Find(id)->beat = {r.d.Find(id)->pos}; r.Look(id); r.Shoot(0.2f); r.Run(1.f); r.in.aim = false; r.d.hero.pos = r.d.Find(id)->pos + Vec3(-100.f, 0.f, 0.f); r.Run(0.4f); }
		CHECKM(Best(r) == 3, "knives %d", Best(r));
	}
	{
		Range r(Weapon::ShepherdsSling); r.in.seen = 0.f;
		for (int i = 0; i < 2; ++i) { const int id = r.Put(Foe::Halberdier, 1300.f, 600.f * static_cast<float>(i), 180.f, 30 + i); r.d.Find(id)->beat = {r.d.Find(id)->pos}; r.d.bag.lure = true; r.Look(r.d.Find(id)->pos + Vec3(0.f, 500.f, 0.f)); r.Shoot(0.4f); r.Run(0.6f); r.in.reload = true; r.Tick(); r.Follow(id, 0.6f); r.Run(0.8f); r.d.ClearFoes(30 + i); r.Run(6.f); }
		CHECKM(Best(r) == 2, "sling %d", Best(r));
	}
	{
		Range r(Weapon::RoadCarbine); r.in.mounted = true; const int id = r.Put(Foe::Halberdier, 1200.f, 0.f, 180.f, 7, true); Hold(r, id, 900.f);
		for (int i = 0; i < 3; ++i) { r.in.pace = 1500.f; r.Look(id); r.in.aim = true; r.Run(0.6f); r.in.braking = true; r.in.pace = 700.f; r.Run(0.3f); r.in.braking = false; r.Look(id); r.Shoot(); r.Run(0.3f); r.in.reload = true; r.Run(3.6f); }
		CHECKM(Best(r) == 3, "carbine %d", Best(r));
	}
	{ Range r(Weapon::GateMusket); for (int i = 0; i < 2; ++i) { const int id = r.Put(Foe::Bulwark, 1000.f, 500.f * static_cast<float>(i), 180.f, 7, true); Hold(r, id, 900.f); r.d.Find(id)->guard = 140.f; r.Look(id); r.Shoot(0.85f); r.Run(0.1f); r.in.reload = true; r.Run(2.98f); } CHECKM(Best(r) == 2, "gate musket %d", Best(r)); }
	{ Range r(Weapon::RainBell); r.d.hero.charges = 3; for (int i = 0; i < 2; ++i) { const int id = r.Put(Foe::Halberdier, 1000.f, 400.f * static_cast<float>(i), 180.f, 7, true); Hold(r, id, 110.f); r.Look(id); r.in.aim = true; r.Run(0.4f); r.in.echo = true; r.Tick(); r.Shoot(0.5f); r.Run(0.9f); r.in.reload = true; r.Run(2.9f); } CHECKM(Best(r) == 2, "rain bell %d", Best(r)); }
	// And for one that has no art: three full shots in one fight, until somebody hurts her.
	{
		const Borrow plain(Weapon::Kingfisher);
		Range r(Weapon::Kingfisher); const int id = r.Put(Foe::Halberdier, 900.f, 0.f, 180.f, 7, true); Hold(r, id, 900.f); r.Look(id);
		r.Shoot(); r.Run(0.4f); r.Shoot(); r.Run(0.4f);
		Strike s; s.damage = 5.f; s.reach = 300.f; r.d.Hit(s, {100.f, 0.f, 0.f}, nullptr); r.Run(0.8f);
		r.Shoot(); r.Run(0.4f); CHECK(Best(r) == 2);
		r.Shoot(); r.Run(0.4f); r.Shoot(); r.Run(0.4f); CHECK(Best(r) == 3);
	}
}

/** What was pressed, thrown or conjured does not get lost, and does not come twice. */
void Loose_()
{
	// A press that was waiting when a blow landed is gone. She does not fire by herself once she can stand again.
	for (const Weapon w : {Weapon::StreetShortbow, Weapon::WatchCrossbow, Weapon::GateMusket, Weapon::CourierKnives})
	{
		Range r(w); r.Look(Vec3(3000.f, 0.f, 140.f));
		r.in.aim = true; r.Run(0.05f); r.in.loose = true; r.Run(0.03f); r.in.loose = false; r.Run(0.02f);
		CHECKM(r.d.hero.aim.tap, "%s: the press does not wait for the aim", GetWeapon(w).name);
		Strike s; s.damage = 5.f; s.reach = 300.f; r.d.Hit(s, {100.f, 0.f, 0.f}, nullptr); r.Tick();
		CHECK(r.d.hero.act == Act::Stagger);
		r.Run(3.f);
		CHECKM(r.d.hero.act == Act::Aim && r.Saw(Ev::Loose) == 0, "%s went off by itself %d times", GetWeapon(w).name, r.Saw(Ev::Loose));
		r.Shoot(); CHECK(r.Saw(Ev::Loose) == 1);
	}
	// There is one wheel. Putting it away does not bring it back any sooner.
	{
		Range r(Weapon::PottersWheel); r.Look(Vec3(3000.f, 0.f, 140.f)); r.Shoot(); r.in.aim = false;
		for (int i = 0; i < 2; ++i) { r.in.ranged = true; r.Run(0.05f); }
		r.Shoot();
		CHECKM(r.d.hero.drawn && r.d.shots.size() == 1 && r.Saw(Ev::Loose) == 1 && r.Saw(Ev::Dry) == 1, "%zu wheels in the air", r.d.shots.size());
		r.in.aim = false; r.Run(4.f); r.Look(Vec3(3000.f, 0.f, 140.f)); r.Shoot(); CHECK(r.Saw(Ev::Loose) == 2);
	}
	// The power she puts on an awakened Hush Bow comes down with the volley, once, on whoever stands nearest to the mark.
	const auto Volley = [](bool infuse, int* burning, float* left) {
		Range h(Weapon::HushBow, 9); h.d.hero.charges = 3; h.in.awaken = true; h.Run(0.6f);
		const int id = h.Put(Foe::Halberdier, 1500.f, 0.f, 180.f, 7, true), by = h.Put(Foe::Halberdier, 1500.f, 180.f, 180.f, 7, true);
		for (const int i : {id, by}) { Fighter* f = h.d.Find(i); f->act = Act::Reel; f->hold = 60.f; f->hp = f->maxHp = f->guard = f->maxGuard = 900.f; }
		h.d.hero.element = Element::Fire; h.Look(id); h.in.aim = true; h.Run(0.2f); h.in.cast = infuse; h.Shoot(); h.in.aim = false;
		*left = h.d.hero.infuse; *burning = 0;
		bool lit[2] = {false, false};
		for (int i = 0; i < 100; ++i) { h.Tick(); lit[0] = lit[0] || h.d.Find(id)->burn > 0.f; lit[1] = lit[1] || h.d.Find(by)->burn > 0.f; }
		*burning = (lit[0] ? 1 : 0) + (lit[1] ? 2 : 0);
		return 1800.f - h.Hp(id) - h.Hp(by);
	};
	int plain = 0, fire = 0; float none = 0.f, spent = 0.f;
	const float cold = Volley(false, &plain, &none), hot = Volley(true, &fire, &spent);
	CHECKM(plain == 0 && fire == 1 && spent <= 0.f && hot > cold + 1.f, "volley %.0f, with fire %.0f, burning %d", static_cast<double>(cold), static_cast<double>(hot), fire);
	// Where only shots count, everything that a shot brings about counts as well.
	const auto Trial = [](Weapon w, bool only) {
		Range h(w, 9); h.d.shotsOnly = only; h.d.hero.charges = 3; if (w == Weapon::HushBow) { h.in.awaken = true; h.Run(0.6f); }
		const int id = h.Put(Foe::Halberdier, 1500.f, 0.f, 180.f, 7, true); Fighter* f = h.d.Find(id); f->act = Act::Reel; f->hold = 60.f; f->hp = f->maxHp = f->guard = f->maxGuard = 900.f;
		h.Look(id); h.in.aim = true; h.Run(0.4f); if (w == Weapon::RainBell) { h.in.echo = true; h.Tick(); } h.Shoot(); h.in.aim = false; h.Run(1.6f);
		return 900.f - h.Hp(id);
	};
	for (const Weapon w : {Weapon::HushBow, Weapon::RainBell}) { const float free = Trial(w, false), only = Trial(w, true); CHECKM(free > 40.f && std::fabs(free - only) < 0.5f, "%s: %.0f, in the trial %.0f", GetWeapon(w).name, static_cast<double>(free), static_cast<double>(only)); }
}

/** The reticle keeps its word: every weapon at every kind of foe, near and far, open and guarded, with and without a power on the shot. */
void Promises()
{
	Rng rng(4711);
	std::vector<Weapon> all;
	for (int i = 0; i < kWeapons; ++i) { if (IsRanged(static_cast<Weapon>(i))) { all.push_back(static_cast<Weapon>(i)); } }
	const Foe kinds[] = {Foe::Husk, Foe::Watchman, Foe::Halberdier, Foe::Bulwark, Foe::Slinger, Foe::Chanter, Foe::Hound, Foe::Veiled, Foe::Musketeer};
	int shots = 0, hits = 0, fates = 0, shares = 0, told[16] = {};
	std::string first;
	for (int k = 0; k < 1500; ++k)
	{
		const Weapon w = all[static_cast<size_t>(rng.I(static_cast<int>(all.size())))];
		const RangedDef& d = GetRanged(w);
		Range r(w);
		const bool aware = rng.P(0.5f);
		const int id = r.Put(kinds[rng.I(9)], rng.R(300.f, d.reach * 1.15f), 0.f, rng.R(0.f, 360.f), 7, aware);
		Fighter* f = r.d.Find(id);
		f->elite = rng.P(0.25f); f->beat = {f->pos}; f->faces = f->yaw; f->cool = f->reveal = 60.f; f->hp = f->maxHp * rng.R(0.2f, 1.f); f->guard = f->maxGuard * rng.R(0.1f, 1.f);
		if (aware) { f->act = rng.P(0.3f) ? Act::GuardBroken : Act::Reel; f->hold = 60.f; }
		if (rng.P(0.2f)) { f->chill = 30.f; } else if (rng.P(0.2f)) { f->burn = 30.f; }
		r.d.hero.element = static_cast<Element>(rng.I(kElements));
		r.Look(id); r.in.aim = true; r.Run(d.raise + 0.05f);
		if (rng.P(0.4f)) { r.in.cast = true; r.Tick(); }
		if (Pulls(d.style)) { r.in.loose = true; r.Run(d.draw * rng.R(0.5f, 1.2f) + rng.R(0.f, 1.5f)); } else { r.Run(rng.R(0.f, 1.5f)); }
		r.Look(id); r.Tick(1.f / 120.f);
		const Foresight said = r.d.foresight;
		const size_t from = r.log.size();
		r.in.loose = !Pulls(d.style); r.Tick(1.f / 120.f);
		for (float t = 0.f; t < d.draw + 0.03f && Throws(d.style); t += 1.f / 120.f) { r.Tick(1.f / 120.f); }
		r.in.loose = false;
		// Fire burns on, so what counts is the first moment.
		float before = r.Hp(id), lost = 0.f; bool dead = false, woke = false;
		for (float t = 0.f; t < 3.f; t += 1.f / 120.f)
		{
			before = r.Hp(id); woke = r.d.Find(id) && r.d.Find(id)->aware != aware; r.Tick(1.f / 120.f); f = r.d.Find(id); dead = !f || !f->Alive();
			if (r.Saw(Ev::Hit) + r.Saw(Ev::Block) + r.Saw(Ev::Slay) > 0) { lost = before - r.Hp(id); break; }
		}
		// Whoever sees her before the shot arrives is no longer who she aimed at.
		if (woke) { continue; }
		bool slay = false, broke = false, turned = false;
		for (size_t i = from; i < r.log.size(); ++i) { const Ev e = r.log[i].type; slay = slay || e == Ev::Slay; broke = broke || e == Ev::GuardBreak; turned = turned || e == Ev::Block; }
		const bool hit = lost > 0.f || dead, miss = said.fate == Fate::Far || said.fate == Fate::None || said.fate == Fate::Cover;
		const Fate got = !hit ? Fate::Far : slay ? Fate::Quiet : dead ? Fate::Kill : broke ? Fate::Break : turned ? Fate::Turned : Fate::Hit;
		++shots; hits += hit ? 1 : 0; ++told[static_cast<int>(got)];
		if (miss == hit || (hit && said.fate != got)) { ++fates; if (first.empty()) { first = std::string(GetWeapon(w).name) + ": " + FateText(said.fate) + ", but " + FateText(got); } }
		else if (hit && !dead && std::fabs(lost - said.share * before) > before * 0.05f + 1.f) { ++shares; }
	}
	std::printf("  %d shots, %d hits, %d ended otherwise than the reticle said, %d took another share\n", shots, hits, fates, shares);
	CHECKM(hits > shots / 2 && told[static_cast<int>(Fate::Break)] > 40 && told[static_cast<int>(Fate::Kill)] > 40 && told[static_cast<int>(Fate::Quiet)] > 40 && told[static_cast<int>(Fate::Turned)] > 10, "%s", "not every ending was tried");
	CHECKM(fates * 100 <= shots && shares * 100 <= shots, "%d wrong endings and %d wrong shares, the first: %s", fates, shares, first.c_str());

	// The two guardians who hide behind others do not give themselves away through the sights.
	Range r(Weapon::GateMusket);
	r.d.StartBoss(Boss::MothOracle, {2000.f, 0.f, 0.f}, 180.f, {2000.f, 0.f, 0.f}, 1400.f, false);
	Fighter* b = r.d.Find(r.d.boss.fighter);
	Shot s; s.hero = s.heavy = true; s.arm = Weapon::GateMusket; s.damage = 60.f; s.guard = 40.f; s.vel = {5000.f, 0.f, 0.f};
	Fighter copy = *b; copy.kind = Foe::Copy; copy.boss = Boss::Count; copy.hp = copy.maxHp = 1.f;
	const Duel::Verdict real = r.d.Judge(s, *b), dust = r.d.Judge(s, copy);
	CHECKM(real.fate == dust.fate && std::fabs(real.share - dust.share) < 0.001f && real.fate != Fate::Kill, "the Oracle %.2f, a copy %.2f", static_cast<double>(real.share), static_cast<double>(dust.share));
	Fighter singer = copy; singer.kind = Foe::Singer; singer.act = Act::Free;
	CHECK(r.d.Judge(s, singer).fate == Fate::Turned);
}

/** The smaller promises: what the seat, the cold, the crouch and tired arms do to an aim. */
void Handling()
{
	// How wide the reticle is after `settle` seconds, on the same bow.
	const auto Wide = [](auto&& how, float settle) { Range r(Weapon::YewLongbow); r.Look(Vec3(3000.f, 0.f, 120.f)); how(r.in, r); r.in.aim = true; for (float t = 0.f; t < settle; t += 1.f / 120.f) { how(r.in, r); r.Tick(1.f / 120.f); } return r.d.hero.aim.spread; };
	const float stands = Wide([](HeroInput&, Range&) {}, 0.8f), crouches = Wide([](HeroInput& in, Range&) { in.crouched = true; }, 0.8f), falls = Wide([](HeroInput& in, Range& r) { in.airborne = true; r.d.hero.pos.z = 400.f; r.vz = 0.f; }, 0.8f);
	CHECKM(crouches < stands * 0.9f && falls > stands * 1.3f, "spread %.2f, crouching %.2f, in the air %.2f", static_cast<double>(stands), static_cast<double>(crouches), static_cast<double>(falls));
	const auto Holds = [&](float s) { return Wide([](HeroInput& in, Range&) { in.loose = true; }, s); };
	const float fresh = Holds(4.f), tired = Holds(9.f);
	CHECKM(tired > fresh * 2.f, "held for four seconds %.2f, for nine %.2f", static_cast<double>(fresh), static_cast<double>(tired));
	// Cold fingers.
	const auto Full = [](float chill) { Range r(Weapon::YewLongbow); r.Look(Vec3(3000.f, 0.f, 120.f)); r.in.aim = r.in.loose = true; float t = 0.f; for (; t < 5.f && r.d.hero.aim.pull < 1.f; t += 1.f / 120.f) { r.d.hero.chill = chill; r.Tick(1.f / 120.f); } return t; };
	CHECK(Full(3.f) > Full(0.f) * 1.08f);
	// From the hip a shot strays further than the reticle sways. Raised to the eye it does not.
	const auto Strays = [](bool aim) {
		Range r(Weapon::StreetShortbow, 24); r.d.assist = 0.f; r.Look(Vec3(3000.f, 0.f, 120.f));
		int out = 0;
		for (int i = 0; i < 16; ++i)
		{
			r.in.aim = aim; r.in.loose = true; r.Run(1.2f); const float spread = r.d.hero.aim.spread, yaw = r.in.aimYaw; r.log.clear(); r.in.loose = false; r.Run(0.05f);
			for (const Event& e : r.log) { if (e.type == Ev::Loose) { out += std::fabs(Wrap180(DirYaw(e.dir) - yaw)) > spread + 0.02f ? 1 : 0; } }
			r.in.aim = false; r.Run(0.6f);
		}
		return out;
	};
	const int hip = Strays(false), eye = Strays(true);
	CHECKM(hip > 1 && eye == 0, "%d of 16 strayed from the hip, %d from the eye", hip, eye);
	// Over the left shoulder the shot leaves on the left.
	const auto Side = [](bool left) { Range r(Weapon::WatchCrossbow); r.d.quiver->left = left; r.Look(Vec3(3000.f, 0.f, 120.f)); r.Shoot(); for (const Event& e : r.log) { if (e.type == Ev::Loose) { return e.pos.y; } } return 0.f; };
	CHECK(Side(true) < -10.f && Side(false) > 10.f);
	// The kick goes into her on foot and into the horse in the saddle.
	const auto Kick = [](bool rides) { Range r(Weapon::RoadCarbine); r.in.mounted = rides; r.Look(Vec3(3000.f, 0.f, 120.f)); r.in.aim = true; r.Run(0.8f); r.in.loose = true; r.Tick(); return -r.d.hero.push.x; };
	CHECK(Kick(false) > 60.f && Kick(true) < 1.f);
	// Loading takes longer at a gallop.
	const auto Loads = [](float pace) { Range r(Weapon::RoadCarbine); r.d.quiver->undone[static_cast<int>(Weapon::RoadCarbine)] = 4; r.in.mounted = true; r.in.pace = pace; r.in.reload = true; r.Tick(); r.in.reload = false; float t = 0.f; for (; t < 12.f && r.Undone() > 0; t += 1.f / 120.f) { r.Tick(1.f / 120.f); } return t; };
	const float halt = Loads(0.f), gallop = Loads(1900.f);
	CHECKM(gallop > halt * 1.25f && gallop < 8.f, "%.2f s at a halt, %.2f at a gallop", static_cast<double>(halt), static_cast<double>(gallop));
	// A soldier who is busy with his ramrod is easier to hurt.
	const auto Hurts = [](bool busy, float* said) { Range r(Weapon::YewLongbow); const int id = r.Put(Foe::Musketeer, 1200.f, 0.f, 180.f, 7, true); Fighter* f = r.d.Find(id); f->hp = f->maxHp = f->guard = f->maxGuard = 900.f; f->act = busy ? Act::Reload : Act::Stagger; f->hold = 60.f; f->t = 0.f; r.Look(id); r.in.aim = r.in.loose = true; r.Run(2.f); *said = r.d.foresight.share * 900.f; r.in.loose = false; r.Run(0.5f); return 900.f - r.Hp(id); };
	float told[2]; const float busy = Hurts(true, told), idle = Hurts(false, told + 1);
	CHECKM(idle > 5.f && std::fabs(busy / idle - kReloadHurt) < 0.02f && std::fabs(told[0] - busy) < 1.5f && std::fabs(told[1] - idle) < 1.5f, "%.1f while loading, %.1f otherwise", static_cast<double>(busy), static_cast<double>(idle));
	// What goes through the first man is weaker for the second.
	{
		Weapon great = Weapon::Count;
		for (int i = 0; i < kWeapons && great == Weapon::Count; ++i) { if (GetRanged(static_cast<Weapon>(i)).style == Style::Greatbow) { great = static_cast<Weapon>(i); } }
		Range r(great); int id[2];
		for (int i = 0; i < 2; ++i) { id[i] = r.Put(Foe::Halberdier, 1200.f + 250.f * static_cast<float>(i), 0.f, 180.f, 7, true); Fighter* f = r.d.Find(id[i]); f->hp = f->maxHp = f->guard = f->maxGuard = 900.f; f->act = Act::Reel; f->hold = 60.f; }
		r.Look(id[0]); r.Shoot(); r.Run(0.6f);
		const float one = 900.f - r.Hp(id[0]), two = 900.f - r.Hp(id[1]);
		CHECKM(one > 10.f && std::fabs(two / one - 0.75f) < 0.02f, "the first lost %.1f, the second %.1f", static_cast<double>(one), static_cast<double>(two));
	}
	// A disc turns round at the end of its reach, and the reticle knows it.
	for (const float over : {-150.f, 200.f})
	{
		Range r(Weapon::PottersWheel); const int id = r.Put(Foe::Halberdier, GetRanged(Weapon::PottersWheel).reach + over, 0.f, 180.f, 7, true); Fighter* f = r.d.Find(id); f->act = Act::Reel; f->hold = 60.f; const float hp = f->hp;
		r.Look(id); r.in.aim = true; r.Run(0.5f); const Fate said = r.d.foresight.fate; r.Shoot(); r.Run(2.f);
		CHECKM(over < 0.f ? said != Fate::Far && r.Hp(id) < hp : said == Fate::Far && r.Hp(id) == hp, "%.0f cm past its reach: %s, %.0f of %.0f left", static_cast<double>(over), FateText(said), static_cast<double>(r.Hp(id)), static_cast<double>(hp));
	}
	// An elite hit while he takes aim counts for the trial. The same hit a moment later does not.
	const auto Counters = [](bool early) {
		Range r(Weapon::GateMusket); const int id = r.Put(Foe::Musketeer, 1200.f, 0.f, 180.f, 7, true); Fighter* f = r.d.Find(id); f->elite = true; f->hp = f->maxHp = f->guard = f->maxGuard = 900.f;
		r.in.aim = true; r.Look(id); r.Run(0.6f);
		for (int i = 0; i < 1200; ++i) { r.d.hero.hp = 100.f; r.Tick(1.f / 120.f); f = r.d.Find(id); if (early ? f->act == Act::Attack : f->act == Act::Reload && r.d.hero.act == Act::Aim && r.d.hero.aim.raise >= 1.f) { break; } }
		r.Look(id); r.in.loose = true; r.Run(0.4f);
		return r.Hp(id) < 900.f ? r.Saw(Ev::EliteCounter) : -1;
	};
	CHECK(Counters(true) == 1 && Counters(false) == 0);
}
} // namespace

int main()
{
	Tables();
	Pull();
	Flight();
	CoverAsked();
	Reload();
	Quiet();
	Signatures();
	Thrown();
	Elements();
	Stances();
	Soldiers();
	HeardFar();
	Trophy();
	Modifiers();
	Pouch();
	Trials();
	Handling();
	Loose_();
	Promises();
	return Done("ranged");
}
