// Where the ranged weapons and the guardians of the far shore meet: the trophies that shoot, what an arrow can do to every ward and
// every thing in an arena, how far off it still counts, the same shot at every frame rate, and what a lost fight gives back.
#include "rig.h"
#include "ab/RangedSign.h"
#include <cstring>
#include <set>
using namespace ab;

namespace
{
double D(float v) { return static_cast<double>(v); }
const Boss kTwelve[] = {Boss::LockWarden, Boss::BasketMaker, Boss::SandAuditor, Boss::CopperHerdsman, Boss::PillarBearer, Boss::CaveListener,
	Boss::Graftmother, Boss::WaxNotary, Boss::Lensmaker, Boss::ReefKnight, Boss::Archivist, Boss::KeeperOfFares};

/** Ren with one ranged weapon in her hands on the flat arena of a guardian. */
struct Range : Bench
{
	explicit Range(Weapon w, int ammo = 30, uint32_t seed = 11)
	{
		std::string err;
		static const std::string json = ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
		graph.Load(json, err); book.Bind(&graph);
		d.Reset(seed); d.Bind(&book, &world); d.Rest(); reins = false;
		d.hero.slots[0] = Weapon::Refrain; d.hero.slots[1] = Weapon::TollGlaive;
		if (IsRanged(w)) { d.hero.ranged = w; d.hero.drawn = true; } else { d.hero.slots[0] = w; }
		for (int& n : d.bag.count) { n = ammo; }
		in.lock = -1;
	}
	Fighter& F() { return *d.Find(d.boss.fighter); }
	/** The guardian stands in the middle and she south of him. He does nothing unless he is let. */
	void Meet(Boss who, float off = 900.f, float arena = 1500.f, bool late = false)
	{
		d.hero.pos = {-off, 0.f, 0.f};
		d.StartBoss(who, {0.f, 0.f, 0.f}, 180.f, {}, arena, false);
		if (late) { F().hp = F().maxHp * 0.4f; Tick(); }
		F().guard = F().maxGuard = 9000.f;
		Calm();
	}
	bool pin = false;                // he also stays where he is
	void Calm() { if (pin) { F().pos = F().vel = {}; } F().cool = 99.f; if (F().act == Act::Attack) { F().act = Act::Free; F().mv = nullptr; } }
	void Look(const Vec3& at)
	{
		for (int i = 0; i < 3; ++i)
		{
			const Vec3 eye = d.hero.pos + Vec3(0.f, 0.f, 140.f) + YawRight(in.aimYaw) * 14.f + YawDir(in.aimYaw) * 52.f, to = at - eye;
			in.aimYaw = DirYaw(to); in.aimPitch = std::atan2(to.z, Len2D(to)) / kDeg;
		}
	}
	void LookAt(const Fighter& f) { Look(f.pos + Vec3(0.f, 0.f, f.height * 0.55f)); }
	void LookAt(const Prop& p) { Look(p.pos + Vec3(0.f, 0.f, p.height * 0.5f)); }
	/** One shot at a point. `still` is how long a full pull is held: more than a settle makes it a steady one. */
	void Shoot(float still = 0.f, float after = 0.5f, bool hold = true)
	{
		const RangedDef& r = GetRanged(d.hero.Current());
		in.aim = true;
		const auto For = [&](float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { if (hold && d.boss.Active()) { Calm(); } Tick(); } };
		if (Pulls(r.style)) { in.loose = true; For(r.raise + r.draw + 0.08f + still); in.loose = false; For(0.04f); }
		else { For(r.raise + 0.08f + still); in.loose = true; For(0.04f); in.loose = false; }
		For(after);
	}
	void Wake() { d.hero.charges = 3; in.awaken = true; Run(0.6f); d.hero.awake = d.hero.awakeMax; }
	void Learn(int mod, bool alt) { const int i = static_cast<int>(d.hero.Current()); d.hero.masteryDone[i] = true; d.hero.modifier[i] = mod; d.hero.altFinisher[i] = alt; }
	Prop* First(PropKind k, bool open = false) { for (Prop& p : d.props) { if (p.kind == k && p.alive && p.life > 0.f && (!open || p.open)) { return &p; } } return nullptr; }
	/** Everything of the arena is put away behind him, so that only his own rule is asked. */
	void Bare() { for (Prop& p : d.props) { if (p.kind != PropKind::Rubble && p.kind != PropKind::AnchorFoot) { p.pos = p.home = Vec3(5000.f + 400.f * static_cast<float>(p.order), 0.f, 0.f); } } }
	int Count(PropKind k) const { int n = 0; for (const Prop& p : d.props) { n += p.kind == k && p.alive && p.life > 0.f; } return n; }
	int Saw(Ev e, const char* tag) const { int n = 0; for (const Event& x : log) { n += x.type == e && std::strcmp(x.tag, tag) == 0; } return n; }
	void Clear() { log.clear(); seen.clear(); }
	int Arrows() const { return d.quiver->Of(Ammo::Arrow); }
	/** Every arrow there is: in the pouch, in walls and bodies, and in the book. */
	int All() const
	{
		int n = Arrows();
		for (const Stuck& k : d.lodged) { n += k.ammo == Ammo::Arrow; }
		for (const Shot& s : d.shots) { n += s.ammo == Ammo::Arrow && s.life > 0.f; }
		for (const ReedArms::Debt& b : d.reedArms.debts) { n += b.ammo == Ammo::Arrow; }
		return n;
	}
	int Post(Foe k, float north, float east = 0.f) { const int id = d.AddFoe(k, {north, east, 0.f}, 180.f, 7); Fighter* f = d.Find(id); f->aware = true; f->cool = 1e6f; f->hp = f->maxHp = 9000.f; f->guard = f->maxGuard = 9000.f; f->act = Act::Reel; f->hold = 1e6f; return id; }
	/** An arrow already in the air, one step in front of him, from the side `yaw` of his face. */
	Shot Before(const Fighter& f, float side, Weapon arm)
	{
		const RangedDef& r = GetRanged(arm);
		Shot s;
		const Vec3 out = YawDir(f.yaw + side);
		s.id = 900000 + static_cast<int>(log.size()) + static_cast<int>(d.shots.size()); s.hero = true; s.arm = arm; s.pos = f.pos + out * (f.radius + 60.f) + Vec3(0.f, 0.f, f.height * 0.5f); s.vel = -out * r.speed;
		s.radius = 8.f; s.damage = r.damage; s.guard = r.guard; s.life = 1.f; s.pull = 0.5f; s.serial = 0x70000000u + static_cast<uint32_t>(++made); s.heavy = r.style == Style::Musket;
		return s;
	}
	int made = 0;
};

// ---- (a) The trophies

void Families()
{
	// Whatever the catalogue calls a bow or a gun is one. Two trophies are, and no other becomes one unnoticed.
	std::set<Weapon> bows;
	for (int b = 0; b < kBosses; ++b) { const Weapon w = TrophyOf(static_cast<Boss>(b)); CHECKM(IsRanged(w) == (KinOf(w) == Weapon::HushBow || w == Weapon::LedgerBow), "%s", GetWeapon(w).name); if (IsRanged(w)) { bows.insert(w); } }
	CHECK(bows == (std::set<Weapon>{Weapon::HushBow, Weapon::LedgerBow}));
	for (const Weapon w : bows) { CHECKM(GetRanged(w).style == Style::Bow && FitsSlot(2, w), "%s", GetWeapon(w).name); }
	// Beams and shards come from things that are swung or raised. They stay in the slots of the blades.
	for (const Weapon w : {Weapon::SunLance, Weapon::CoralBuckler}) { CHECKM(!IsRanged(w) && !FitsSlot(2, w) && FitsSlot(0, w), "%s", GetWeapon(w).name); }
	const WeaponDef& book = GetWeapon(Weapon::LedgerBow);
	CHECK(std::strstr(book.trial, "missed arrows") && book.trialGoal == 5 && std::strcmp(book.mods[0].name, "Compound Interest") == 0 && std::strcmp(book.mods[1].name, "Petty Cash") == 0);
	const WeaponDef& hush = GetWeapon(Weapon::HushBow);
	CHECK(std::strstr(hush.trial, "falling volley") && hush.trialGoal == 3);
}

void Debt()
{
	struct Told { int flew = 0, spent = 0, owed = 0, book = 0; float hurt = 0.f; };
	const auto Quick = [](bool awake, int foe) {
		Range r(Weapon::LedgerBow);
		const int id = foe ? r.Post(Foe::Halberdier, 1500.f) : -1;
		r.world.boxes.push_back({{2600.f, -3000.f, 0.f}, {2700.f, 3000.f, 900.f}});
		if (awake) { r.Wake(); }
		if (foe) { r.LookAt(*r.d.Find(id)); } else { r.Look({2600.f, 300.f, 200.f}); }
		std::set<int> flew;
		r.in.aim = r.in.loose = true;
		const RangedDef& d = GetRanged(Weapon::LedgerBow);
		for (float t = 0.f; t < d.raise + d.draw + 0.1f; t += 1.f / 60.f) { r.Tick(); }
		CHECK(r.d.hero.aim.pull >= 1.f && r.d.hero.aim.steady < 0.6f);
		r.in.loose = false;
		for (int i = 0; i < 150; ++i) { r.Tick(1.f / 120.f); for (const Shot& s : r.d.shots) { flew.insert(s.id); } }
		Told t; t.flew = static_cast<int>(flew.size()); t.spent = 30 - r.Arrows(); t.owed = static_cast<int>(r.d.reedArms.debts.size());
		for (const ReedArms::Debt& b : r.d.reedArms.debts) { t.book += b.ammo == Ammo::Arrow; }
		if (foe) { t.hurt = 9000.f - r.d.Find(id)->hp; }
		CHECKM(r.All() == 30, "%d arrows of 30", r.All());
		CHECK(r.seen[Ev::Loose] == 1);
		return t;
	};
	const Told plain = Quick(false, 1), fan = Quick(true, 1), wide = Quick(true, 0), wall = Quick(false, 0);
	std::printf("  ledger bow: asleep %d arrow for %.0f, awake %d for %.0f and %d owed, all missed %d owed, %d of them real\n", plain.flew, D(plain.hurt), fan.flew, D(fan.hurt), fan.owed, wide.owed, wide.book);
	CHECK(plain.flew == 1 && plain.spent == 1 && plain.owed == 0 && wall.owed == 0 && wall.spent == 1);
	CHECK(fan.flew == 3 && fan.spent == 1 && fan.owed == 2 && fan.book == 0);
	CHECK(wide.owed == 3 && wide.book == 1 && wide.spent == 1);
	// The one that hits does a little less than an ordinary arrow, before the skill of the awakening.
	CHECKM(fan.hurt > plain.hurt * 0.80f && fan.hurt < plain.hurt * 0.90f, "%.1f and %.1f", D(fan.hurt), D(plain.hurt));
}

/** Two quick shots beside him, then a steady one: what has been owed arrives together. */
void Collect()
{
	const auto Pay = [](int mod, int how) {
		Range r(Weapon::LedgerBow);
		const int id = r.Post(Foe::Halberdier, 1400.f);
		r.world.boxes.push_back({{2600.f, -4000.f, 0.f}, {2700.f, 4000.f, 1500.f}});
		if (mod) { r.Learn(mod, false); }
		r.Wake();
		for (int i = 0; i < 2; ++i) { r.Look({2600.f, 1600.f, 300.f}); r.Shoot(0.f, 1.0f); r.d.hero.awake = r.d.hero.awakeMax; }
		CHECKM(r.d.reedArms.debts.size() == 6 && r.d.lodged.empty(), "%zu owed", r.d.reedArms.debts.size());
		const float hp = r.d.Find(id)->hp;
		float own = 0.f;
		if (how == 0)
		{
			r.LookAt(*r.d.Find(id));
			r.in.aim = r.in.loose = true;
			for (int i = 0; i < 120 && r.d.hero.aim.steady < 0.98f; ++i) { r.Tick(); }
			own = r.d.foresight.share * hp;
			r.in.loose = false; r.Run(1.6f);
		}
		else if (how == 1) { r.in.aim = false; r.Run(0.3f); r.in.lock = id; r.in.awaken = true; r.Run(1.6f); }     // the same button again
		else { r.in.aim = false; r.Run(0.2f); r.in.lock = id; r.d.hero.awake = 0.02f; r.Run(1.6f); }                // or by itself, at the end
		int trial = 0;
		for (const Event& e : r.log) { if (e.type == Ev::Trial && static_cast<Weapon>(e.a) == Weapon::LedgerBow) { trial = std::max(trial, e.b); } }
		CHECKM(r.d.reedArms.debts.empty() && trial == 6, "%d: %d settled", how, trial);
		CHECKM(r.All() == 30, "%d: %d arrows of 30", how, r.All());
		// Two of them were real. They stick in him now, not in the wall.
		int in = 0; for (const Stuck& k : r.d.lodged) { in += k.foe == id; }
		CHECKM(in == (how == 0 ? 3 : 2), "%d: %d in him", how, in);
		return hp - r.d.Find(id)->hp - own;
	};
	const float steady = Pay(0, 0), again = Pay(0, 1), end = Pay(0, 2), interest = Pay(1, 1);
	std::printf("  six arrows owed: %.0f by a steady shot, %.0f by the button, %.0f at the end, %.0f with interest\n", D(steady), D(again), D(end), D(interest));
	CHECK(again > 90.f && std::fabs(steady - again) < 4.f && std::fabs(end - again) < 1.f);
	CHECKM(std::fabs(interest / again - 1.3f) < 0.01f, "%.3f", D(interest / again));
	{ // The page holds twelve lines. What does not fit lies in the grass, and nobody pays for it.
		Range r(Weapon::LedgerBow);
		r.world.boxes.push_back({{1600.f, -4000.f, 0.f}, {1700.f, 4000.f, 1500.f}});
		r.Wake();
		for (int i = 0; i < 6; ++i) { r.Look({1600.f, 200.f, 300.f}); r.Shoot(0.f, 0.6f); r.d.hero.awake = r.d.hero.awakeMax; }
		CHECKM(r.d.reedArms.debts.size() == 12 && r.All() == 30 && r.Arrows() == 24, "%zu owed, %d arrows", r.d.reedArms.debts.size(), r.All());
		r.in.aim = false; r.d.hero.awake = 0.02f; r.Run(0.5f);
		CHECKM(r.d.reedArms.debts.empty() && r.All() == 30 && r.d.lodged.size() == 6, "%d arrows, %zu to be found", r.All(), r.d.lodged.size());
		for (const Stuck& k : r.d.lodged) { CHECKM(k.pos.z < 10.f, "one hangs at %.0f", D(k.pos.z)); }
	}
}

void Lessons()
{
	// Paid in Full: five small arrows after a steady shot, never after a quick one, and one arrow out of the pouch.
	for (const bool alt : {false, true})
	{
		for (const float still : {0.f, 1.0f})
		{
			Range r(Weapon::LedgerBow);
			const int id = r.Post(Foe::Halberdier, 900.f);
			r.Learn(0, alt);
			r.LookAt(*r.d.Find(id)); r.in.aim = r.in.loose = true;
			r.Run(0.18f + 0.62f + 0.05f + still); r.in.loose = false;
			std::set<int> flew;
			for (int i = 0; i < 120; ++i) { r.Tick(1.f / 120.f); for (const Shot& s : r.d.shots) { flew.insert(s.id); } }
			CHECKM(static_cast<int>(flew.size()) == (alt && still > 0.f ? 6 : 1) && r.Arrows() == 29 && r.All() == 30, "%zu flew", flew.size());
		}
	}
	// Petty Cash: nobody can parry with a string in her hand, so every third steady hit counts instead.
	int paid[2] = {};
	for (const int mod : {0, 2})
	{
		Range r(Weapon::LedgerBow);
		const int id = r.Post(Foe::Halberdier, 900.f);
		if (mod) { r.Learn(mod, false); }
		for (int i = 0; i < 6; ++i) { r.LookAt(*r.d.Find(id)); r.d.hero.charges = 0; r.Shoot(0.9f, 0.6f); paid[mod / 2] += r.d.hero.charges; }
		for (int i = 0; i < 6; ++i) { r.LookAt(*r.d.Find(id)); r.d.hero.charges = 0; r.Shoot(0.f, 0.6f); CHECK(r.d.hero.charges == 0); }
	}
	CHECKM(paid[0] == 0 && paid[1] == 2, "%d without, %d with", paid[0], paid[1]);
}

/** The Hush Bow against a guardian: the volley answers to his rule like a cut, and to the distance like an arrow. */
void Rain()
{
	const auto Fall = [](bool awake, bool open, float off, Boss who) {
		Range r(Weapon::HushBow);
		r.Meet(who, off, 3200.f);
		if (awake) { r.Wake(); r.d.hero.pos = {-off, 0.f, 0.f}; }
		const float hp = r.F().hp;
		r.LookAt(r.F());
		r.in.aim = r.in.loose = true;
		for (int i = 0; i < 54; ++i) { r.Calm(); r.F().pos = {}; r.F().yaw = 180.f; r.Tick(); }
		r.in.loose = false;
		for (int i = 0; i < 100; ++i) { r.Calm(); r.F().pos = {}; r.d.hero.pos = {-off, 0.f, 0.f}; if (open) { r.F().act = Act::Exposed; r.F().t = 0.f; r.F().hold = 9.f; } r.Tick(); }
		CHECK(r.seen[Ev::Volley] == (awake ? 1 : 0) && r.Arrows() == 29);
		return hp - r.F().hp;
	};
	const float shot = Fall(false, false, 700.f, Boss::WaxNotary), rain = Fall(true, false, 700.f, Boss::WaxNotary), open = Fall(true, true, 700.f, Boss::WaxNotary), far = Fall(true, false, 2400.f, Boss::WaxNotary);
	std::printf("  hush bow on the Notary: arrow %.0f, volley %.0f, on an open guard %.0f, from 24 m %.1f\n", D(shot), D(rain), D(open), D(far));
	CHECKM(rain > shot * 1.5f && std::fabs(open / rain - 1.4f / 0.35f) < 0.05f, "%.2f", D(open / rain));
	CHECKM(std::fabs(far / rain - 0.25f) < 0.01f, "%.3f", D(far / rain));
}

/** The lance and the buckler are not aimed, but what leaves them meets the same arenas. */
void Beams()
{
	{ // Noon goes through him and reaches the root behind.
		Range r(Weapon::SunLance);
		r.Meet(Boss::Graftmother, 330.f);
		Prop* p = r.First(PropKind::Root); const int id = p->id;
		p->pos = p->home = {700.f, 0.f, 0.f}; p->open = true; r.d.delta.lit = 1; r.d.delta.passes = 1;
		r.Wake(); r.d.hero.pos = {-330.f, 0.f, 0.f};
		r.in.aimYaw = 0.f; r.d.hero.yaw = 0.f; r.in.lock = r.d.boss.fighter; r.in.heavy = true;
		for (int i = 0; i < 90; ++i) { r.Calm(); r.F().pos = {}; r.Tick(); }
		bool cut = false; for (const Event& e : r.log) { cut = cut || (e.type == Ev::PropHit && e.a == id); }
		CHECKM(r.Saw(Ev::Volley, "noon") == 1 && cut, "noon %d", r.Saw(Ev::Volley, "noon"));
	}
	{ // Shards that the reef has kept fly out and hurt him from where she stands.
		Range r(Weapon::CoralBuckler);
		r.Meet(Boss::Lensmaker, 1100.f);
		r.Wake(); r.d.hero.pos = {-1100.f, 0.f, 0.f};
		for (Prop& p : r.d.props) { p.pos.y += 900.f; p.home = p.pos; }
		r.d.arms.shards = 4; r.d.arms.shardForce = 60.f;
		const float hp = r.F().hp;
		r.in.aimYaw = 0.f; r.in.lock = r.d.boss.fighter;
		for (int i = 0; i < 90; ++i) { r.Calm(); r.F().pos = {}; r.Tick(); }
		CHECKM(r.Saw(Ev::Volley, "shards") == 1 && r.F().hp < hp - 5.f, "%.1f", D(hp - r.F().hp));
	}
}
// ---- (b) What the guardians make of it

/** For every guardian in every state of his rule: the reticle knows beforehand what the hit will do. */
void Wards()
{
	struct State { Boss who; const char* name; float side; float least, most; bool opens; void (*set)(Range&); };
	const auto Move_ = [](Range& r, const char* id) { Fighter& f = r.F(); for (const BossMove& m : GetBoss(f.boss).moves) { if (std::strcmp(m.move.id, id) == 0) { f.act = Act::Attack; f.mv = &m.move; f.t = 0.1f; f.hold = m.move.total; } } };
	static const auto Do = Move_;
	const State all[] = {
		{Boss::LockWarden, "his water", 0.f, 0.42f, 0.42f, false, [](Range&) {}},
		{Boss::BasketMaker, "her reed", 0.f, 0.45f, 0.45f, false, [](Range&) {}},
		{Boss::SandAuditor, "his book", 0.f, 0.45f, 0.45f, false, [](Range&) {}},
		{Boss::CopperHerdsman, "the herd round him", 0.f, 0.25f, 0.25f, false, [](Range&) {}},
		{Boss::CopperHerdsman, "the herd out", 0.f, 1.f, 1.f, true, [](Range& r) { r.d.reed.stage = 2; r.d.reed.t = 0.f; r.d.reed.span = 6.f; }},
		{Boss::CopperHerdsman, "from the saddle", 0.f, 0.35f, 0.35f, false, [](Range& r) { r.d.reed.stage = 2; r.d.reed.span = 6.f; r.in.mounted = true; r.in.move = {}; r.Tick(1.f / 120.f); }},
		{Boss::CopperHerdsman, "through the dust", 0.f, 0.35f, 0.35f, false, [](Range& r) { r.d.reed.stage = 2; r.d.reed.span = 6.f; r.d.hero.pos = {-1400.f, 0.f, 0.f}; }},
		{Boss::PillarBearer, "his pillar", 0.f, 0.29f, 0.29f, false, [](Range&) {}},
		{Boss::CaveListener, "it hears", 0.f, 0.42f, 0.42f, false, [](Range&) {}},
		{Boss::CaveListener, "in the noise", 0.f, 1.f, 1.f, true, [](Range& r) { r.d.AddFoe(Foe::Dummy, {-900.f, 500.f, 0.f}, 0.f, 3); r.d.reed.masked = true; Prop p; p.id = 77; p.kind = PropKind::Rubble; p.pos = p.home = r.d.hero.pos + Vec3(0.f, 300.f, 0.f); p.life = 5.f; r.d.props.push_back(p); }},
		{Boss::CaveListener, "in the noise, from far", 0.f, 0.42f, 0.42f, false, [](Range& r) { r.d.hero.pos = {-1450.f, 0.f, 0.f}; r.d.reed.masked = true; Prop p; p.id = 77; p.kind = PropKind::Rubble; p.pos = p.home = r.d.hero.pos + Vec3(0.f, 300.f, 0.f); p.life = 5.f; r.d.props.push_back(p); }},
		{Boss::Graftmother, "a root is lit", 0.f, 0.45f, 0.45f, false, [](Range& r) { r.d.delta.lit = 1; }},
		{Boss::Graftmother, "no root is lit", 0.f, 0.7f, 0.7f, false, [](Range&) {}},
		{Boss::WaxNotary, "the deed", 0.f, 0.35f, 0.35f, false, [](Range&) {}},
		{Boss::Lensmaker, "by day", 0.f, 0.42f, 0.42f, false, [](Range&) {}},
		{Boss::Lensmaker, "at noon", 0.f, 0.2f, 0.2f, false, [](Range& r) { Do(r, "lens_noon"); }},
		{Boss::ReefKnight, "high water", 0.f, 0.25f, 0.25f, false, [](Range&) {}},
		{Boss::ReefKnight, "low water", 0.f, 0.40f, 0.40f, false, [](Range& r) { r.d.delta.mode = 2; r.d.delta.t = 0.f; }},
		{Boss::Archivist, "his pen", 0.f, 0.42f, 0.42f, false, [](Range&) {}},
		{Boss::Archivist, "reading", 0.f, 0.25f, 0.25f, false, [](Range& r) { r.d.delta.mode = 1; r.d.delta.pages = 3; Do(r, "arch_read"); }},
		{Boss::KeeperOfFares, "the scales", 0.f, 0.4f, 0.4f, false, [](Range&) {}},
		{Boss::KeeperOfFares, "between his hands", 0.f, 0.12f, 0.12f, false, [](Range& r) { r.d.delta.mode = 2; }},
		{Boss::KeeperOfFares, "the empty hand", 90.f, 1.2f, 1.2f, true, [](Range& r) { r.d.delta.mode = 2; r.d.delta.hand = 0; }},
		{Boss::KeeperOfFares, "the coin", -90.f, 0.05f, 0.05f, false, [](Range& r) { r.d.delta.mode = 2; r.d.delta.hand = 0; }}};
	std::set<Boss> met;
	for (const State& s : all)
	{
		for (const Weapon arm : {Weapon::StreetShortbow, Weapon::WatchCrossbow, Weapon::CourierKnives, Weapon::GateMusket})
		{
			const bool powder = GetRanged(arm).style == Style::Musket;
			Range r(arm);
			r.Meet(s.who); s.set(r); r.Bare();
			Fighter& f = r.F();
			const Shot shot = r.Before(f, s.side, arm);
			const Duel::Verdict v = r.d.Judge(shot, f);
			const float hp = f.hp, base = shot.damage;
			const int opened = r.seen[Ev::Expose];
			r.d.shots.push_back(shot);
			r.Tick(1.f / 60.f); r.Tick(1.f / 60.f);
			const float share = (hp - r.F().hp) / base;
			const bool deaf = s.who == Boss::CaveListener && s.opens && powder;       // a matchlock is louder than the stones
			CHECKM(share > (deaf ? 0.42f : s.least) - 0.004f && share < (deaf ? 0.42f : s.most) + 0.004f, "%s, %s, %s: %.3f of the blow", GetBoss(s.who).name, s.name, GetWeapon(arm).name, D(share));
			CHECKM(((r.seen[Ev::Expose] > opened) == (s.opens && !deaf)), "%s, %s, %s", GetBoss(s.who).name, s.name, GetWeapon(arm).name);
			// The one thing it does not know is where the coin is.
			const bool coin = s.who == Boss::KeeperOfFares && s.side != 0.f;
			if (coin) { CHECKM(std::fabs(v.damage - base * 1.2f) < 0.01f && std::strcmp(v.why, "One guess") == 0 && v.fate == Fate::Hit, "%s: %.1f, %s", s.name, D(v.damage), v.why); continue; }
			CHECKM(std::fabs(v.damage - (hp - r.F().hp)) < 0.02f, "%s, %s, %s: foretold %.2f, was %.2f", GetBoss(s.who).name, s.name, GetWeapon(arm).name, D(v.damage), D(hp - r.F().hp));
			CHECKM((v.fate == Fate::Break) == (s.opens && !deaf) && (v.fate == Fate::Turned) == !(s.opens && !deaf), "%s, %s: %s", GetBoss(s.who).name, s.name, FateText(v.fate));
			met.insert(s.who);
		}
	}
	CHECK(met.size() == 12);
}

/** From out of his reach a shot counts for a quarter, and it brings him. Measured on whoever can be stood away from. */
void Reach()
{
	int out = 0;
	for (int b = 0; b < kBosses; ++b)
	{
		const Boss who = static_cast<Boss>(b);
		if (who == Boss::MothOracle) { continue; }     // her copies decide how much a hit is worth
		float most[3] = {};
		for (int clause = 0; clause < (who == Boss::WaxNotary ? 3 : 1); ++clause) { for (size_t i = 0; i < GetBoss(who).moves.size(); ++i) { const BossMove& m = GetBoss(who).moves[i]; if (m.weight > 0.f && m.phase == 0 && (who != Boss::WaxNotary || static_cast<int>(i) / 2 == clause)) { most[clause] = std::max(most[clause], m.maxRange); } } }
		for (int clause = 0; clause < (who == Boss::WaxNotary ? 3 : 1); ++clause)
		{
			float got[2] = {};
			const char* why[2] = {"", ""};
			for (int k = 0; k < 2; ++k)
			{
				Range r(Weapon::YewLongbow);
				r.Meet(who, 900.f, 9000.f); r.Bare();
				if (who == Boss::WaxNotary) { r.d.delta.mode = clause; }
				Fighter& f = r.F();
				r.d.hero.pos = {-(most[clause] + f.radius + (k ? 60.f : -60.f)), 0.f, 0.f};
				const Shot shot = r.Before(f, 0.f, Weapon::YewLongbow);
				const Duel::Verdict v = r.d.Judge(shot, f);
				const float hp = f.hp;
				r.d.shots.push_back(shot);
				r.Tick(1.f / 60.f); r.Tick(1.f / 60.f);
				got[k] = hp - r.F().hp; why[k] = v.why;
				CHECKM(std::fabs(v.damage - got[k]) < 0.02f || who == Boss::GlassDancer || who == Boss::PorcelainRegent, "%s: foretold %.2f, was %.2f", GetBoss(who).name, D(v.damage), D(got[k]));
				CHECKM(who == Boss::GlassDancer || (k ? r.d.boss.hunt > 2.5f : r.d.boss.hunt > 1.5f && r.d.boss.hunt < 2.1f), "%s: %.1f", GetBoss(who).name, D(r.d.boss.hunt));
			}
			if (who == Boss::GlassDancer) { continue; }    // a hit finds her, from wherever it comes
			CHECKM(std::fabs(got[1] / got[0] - 0.25f) < 0.01f && std::strstr(why[1], "Too far") && !std::strstr(why[0], "Too far"), "%s: %.1f inside, %.1f outside his reach of %.0f", GetBoss(who).name, D(got[0]), D(got[1]), D(most[clause]));
			++out;
		}
	}
	CHECKM(out == kBosses, "%d", out);
	// He comes for whoever does it. She walks backwards with the string drawn and does not get away.
	const auto Close = [](bool shoot) {
		Range r(Weapon::YewLongbow);
		r.d.invincible = true;
		r.Meet(Boss::WaxNotary, 2900.f, 9000.f);
		r.d.delta.mode = 1; r.d.delta.wait = 99.f;
		if (shoot) { r.d.shots.push_back(r.Before(r.F(), 0.f, Weapon::YewLongbow)); r.Tick(); r.Tick(); CHECK(r.d.boss.hunt > 2.9f); }
		const float from = Dist2D(r.F().pos, r.d.hero.pos);
		r.in.aim = false; r.F().cool = 99.f;
		r.Run(1.5f);
		return (from - Dist2D(r.F().pos, r.d.hero.pos)) / 1.5f;
	};
	const float calm = Close(false), hunted = Close(true);
	std::printf("  the Notary comes on at %.0f cm/s, after a shot from 29 m at %.0f\n", D(calm), D(hunted));
	CHECK(calm > 300.f && calm < 380.f && hunted > 600.f);
}

/** Backing away or walking along in front of him with the string drawn is no way to stay whole. A dodge is. */
void Chased()
{
	// 0 he has not been shot at, 1 he has, 2 she dodges
	const auto Blow_ = [](const char* id, float off, const Vec3& walk, int how) {
		Range r(Weapon::YewLongbow);
		r.Meet(Boss::KeeperOfFares, off, 4000.f);
		r.LookAt(r.F()); r.in.aim = true; r.in.move = walk; r.Run(0.5f);
		const Vec3 at = r.d.hero.pos;
		r.F().pos = at + Vec3(off, 0.f, 0.f); r.F().yaw = 180.f;
		Fighter& f = r.F();
		for (const BossMove& m : GetBoss(Boss::KeeperOfFares).moves) { if (std::strcmp(m.move.id, id) == 0) { f.act = Act::Attack; f.mv = &m.move; f.t = 0.f; f.serial = 0x60000000u; } }
		r.d.boss.hunt = how > 0 ? 9.f : 0.f;
		const float first = f.mv->FirstHit(); const float last = f.mv->total + 1.6f;
		for (float t = 0.f; t < last; t += 1.f / 60.f) { r.F().cool = 99.f; if (how == 2 && t > first - 0.08f && t < first - 0.06f) { r.in.dodge = true; } r.Tick(); }
		return 100.f - r.d.hero.hp;
	};
	const Vec3 back(-1.f, 0.f, 0.f), along(0.f, 1.f, 0.f);
	const float calm = Blow_("fare_weight", 620.f, back, 0), after = Blow_("fare_weight", 620.f, back, 1), rolled = Blow_("fare_weight", 620.f, back, 2);
	const float wide = Blow_("fare_coins", 1700.f, along, 0), led = Blow_("fare_coins", 1700.f, along, 1);
	std::printf("  backing away from the weight: %.0f before a shot, %.0f after, %.0f with a dodge. Walking along before the coins: %.0f and %.0f\n", D(calm), D(after), D(rolled), D(wide), D(led));
	CHECK(calm == 0.f && after > 15.f && rolled == 0.f);
	CHECK(wide == 0.f && led > 8.f);
}

/** One arrow or several at whatever stands in the arena. */
void Things()
{
	// A lit root: points cut half as deep as edges, and what is cut through opens her.
	const auto Root = [](Weapon w) {
		Range r(w);
		r.Meet(Boss::Graftmother, 1100.f);
		r.F().pos = {0.f, 900.f, 0.f};
		Prop* p = r.First(PropKind::Root);
		p->open = true; p->pos = p->home = {0.f, -300.f, 0.f}; r.d.delta.lit = 1; r.d.delta.passes = 1;
		int n = 0;
		while (r.seen[Ev::Expose] == 0 && n < 6)
		{
			for (Prop& q : r.d.props) { if (q.kind == PropKind::Root && q.open) { q.t = 0.f; r.LookAt(q); } else if (q.kind == PropKind::Root) { q.pos.x = q.home.x = 1300.f; } }
			if (GetRanged(w).stages > 0) { r.d.quiver->undone[static_cast<int>(w)] = 0; }
			r.Tick(); CHECKM(r.d.hero.act != Act::Aim || r.d.foresight.fate == Fate::Hit || r.d.foresight.fate == Fate::Empty || r.d.foresight.fate == Fate::Unloaded, "%s: %s", GetWeapon(w).name, FateText(r.d.foresight.fate));
			r.Shoot(0.f, 1.1f); ++n;
		}
		CHECKM(r.Saw(Ev::Expose, "The graft is cut") == 1, "%s", GetWeapon(w).name);
		return n;
	};
	const int bow = Root(Weapon::HushBow), yew = Root(Weapon::YewLongbow), gun = Root(Weapon::GateMusket), knife = Root(Weapon::CourierKnives);
	std::printf("  a lit root falls to %d arrows, %d from the longbow, %d balls, %d knives\n", bow, yew, gun, knife);
	CHECK(bow == 3 && yew == 2 && gun == 1 && knife == 3);

	// A seal: the right one voids the deed. The wrong one flings its wax to where she stands, however far that is.
	for (int how = 0; how < 3; ++how)
	{
		Range r(Weapon::HushBow);
		r.Meet(Boss::WaxNotary, 1000.f);
		r.F().pos = {0.f, 900.f, 0.f};
		r.d.delta.mode = 1; r.d.delta.wait = 60.f;
		int id = -1;
		for (Prop& q : r.d.props) { if (q.kind == PropKind::SealStand) { if ((q.order == 1) == (how == 0) && id < 0) { id = q.id; q.pos = q.home = {0.f, -100.f, 0.f}; } else { q.pos.x += 5000.f; q.home = q.pos; } } }
		r.Look({0.f, -100.f, 85.f}); r.in.aim = r.in.loose = true; r.Run(0.9f);
		CHECKM(r.d.foresight.fate == Fate::Hit && std::strcmp(r.d.foresight.why, "One guess") == 0, "%s", FateText(r.d.foresight.fate));
		r.in.loose = false; r.Calm(); r.Run(0.3f);
		if (how == 0) { CHECK(r.Saw(Ev::Expose, "The deed is void") == 1); continue; }
		CHECK(r.seen[Ev::Expose] == 0 && r.Saw(Ev::Telegraph, "wrong seal") == 1);
		r.in.aim = false; r.in.move = how == 2 ? Vec3(-1.f, 0.f, 0.f) : Vec3();
		for (int i = 0; i < 60; ++i) { r.Calm(); r.Tick(); }
		CHECKM(how == 2 ? r.d.hero.hp > 99.f : r.d.hero.hp < 95.f, "%d: %.0f health", how, D(r.d.hero.hp));
	}

	// Baskets: she is found by the one that is right, and thorns come up under whoever shoots at another.
	for (const bool right : {true, false})
	{
		Range r(Weapon::HushBow);
		r.Meet(Boss::BasketMaker, 1300.f);
		r.d.reed.wait = 0.f; r.F().cool = 99.f;
		for (int i = 0; i < 200 && r.d.reed.stage != 2; ++i) { r.d.hero.pos = {-1300.f, 0.f, 0.f}; r.Tick(); }
		CHECK(r.d.reed.stage == 2 && r.Count(PropKind::Basket) == 4);
		const Prop* p = nullptr; std::set<int> fates; std::set<std::string> words;
		for (int i = 0; i < 4; ++i)
		{
			int k = 0; p = nullptr;
			for (const Prop& q : r.d.props) { if (q.kind == PropKind::Basket && k++ == i) { p = &q; } }
			for (int n = 0; n < 24; ++n) { r.LookAt(*p); r.in.aim = true; r.Tick(); }
			// Only what nothing stands in front of can be compared.
			if (r.d.foresight.fate != Fate::None) { fates.insert(static_cast<int>(r.d.foresight.fate)); words.insert(r.d.foresight.why); CHECK(r.d.foresight.foe == -1); }
		}
		CHECKM(fates == std::set<int>{static_cast<int>(Fate::Hit)} && words == std::set<std::string>{"One guess"}, "the sights know %zu kinds of basket", fates.size());
		bool shot = false;
		for (int i = 0; i < 600 && !r.d.reed.wrong && r.seen[Ev::Expose] == 0 && r.d.reed.stage == 2; ++i)
		{
			p = nullptr;
			for (const Prop& q : r.d.props) { if (q.kind == PropKind::Basket && (q.id == r.d.reed.truth) == right && (!p || Dist2D(q.pos, r.d.hero.pos) < Dist2D(p->pos, r.d.hero.pos))) { p = &q; } }
			const Vec3 lead = p->pos + YawDir(p->yaw) * (340.f * Dist2D(p->pos, r.d.hero.pos) / 5000.f) + Vec3(0.f, 0.f, 110.f);
			r.d.hero.pos = {-1300.f, 0.f, 0.f}; r.Look(lead); r.in.aim = true;
			r.in.loose = r.d.hero.aim.pull < 1.f && !shot; shot = shot || r.d.hero.aim.pull >= 1.f;
			if (r.d.shots.empty() && shot && r.d.hero.aim.pull <= 0.f && r.d.hero.aim.recover <= 0.f) { shot = false; }
			r.Tick();
		}
		if (right) { CHECK(r.Saw(Ev::Expose, "The wake gave her away") == 1); continue; }
		CHECK(r.seen[Ev::Expose] == 0 && r.Saw(Ev::PropBroken, "basket") == 1);
		r.in.aim = r.in.loose = false; r.Tick(); r.Tick();
		const Prop* mark = r.First(PropKind::Omen);
		CHECKM(mark && Dist2D(mark->pos, r.d.hero.pos) < 60.f, "thorns %.0f away", D(mark ? Dist2D(mark->pos, r.d.hero.pos) : -1.f));
		r.d.hero.hp = 100.f; r.Run(1.1f);
		CHECKM(r.d.hero.hp < 95.f, "%.0f", D(r.d.hero.hp));
	}

	// A falling page is caught by the arrow that goes through it, and the arrow flies on.
	{
		Range r(Weapon::HushBow);
		r.Meet(Boss::Archivist, 1000.f);
		r.F().pos = {0.f, 1200.f, 0.f}; r.d.delta.wait = 0.f;
		for (int i = 0; i < 30 && r.d.delta.mode != 1; ++i) { r.Tick(); }
		CHECK(r.d.delta.mode == 1 && r.Count(PropKind::Page) == 3);
		int k = 0;
		for (Prop& q : r.d.props) { if (q.kind == PropKind::Page) { q.home = {-300.f + 300.f * static_cast<float>(k), 0.f, 0.f}; q.pos = q.home + Vec3(0.f, 0.f, 140.f); q.t = 140.f / 260.f; ++k; } }
		Shot s = r.Before(r.F(), 0.f, Weapon::HushBow); s.pos = {-600.f, 0.f, 130.f}; s.vel = {5000.f, 0.f, 0.f};
		r.d.shots.push_back(s);
		for (int i = 0; i < 12; ++i) { r.Tick(); }
		CHECKM(r.Saw(Ev::Mark, "page") == 3 && r.Saw(Ev::Expose, "He loses his place") == 1, "%d pages", r.Saw(Ev::Mark, "page"));
		CHECK(!r.d.shots.empty() && r.d.shots[0].pos.x > 300.f);
	}

	// The foot he stands on: from behind it counts, from the front his legs are in the way.
	for (const bool behind : {true, false})
	{
		Range r(Weapon::HushBow);
		r.Meet(Boss::ReefKnight, 900.f);
		r.d.delta.mode = 2; r.d.delta.t = 0.f; r.d.delta.tide = 0.f;
		Prop* foot = r.First(PropKind::AnchorFoot); foot->open = true; foot->hp = 80.f; const int id = foot->id;
		r.F().yaw = behind ? 0.f : 180.f;
		for (int i = 0; i < 4; ++i)
		{
			for (int k = 0; k < 90; ++k) { r.Calm(); r.F().yaw = behind ? 0.f : 180.f; const Prop* q = nullptr; for (const Prop& z : r.d.props) { if (z.id == id) { q = &z; } } if (q) { r.LookAt(*q); } r.in.aim = true; r.in.loose = k > 12 && k < 60; r.Tick(); if (r.seen[Ev::Expose]) { break; } }
			if (r.seen[Ev::Expose]) { break; }
		}
		CHECKM((r.Saw(Ev::Expose, "His footing goes") == 1) == behind, "behind %d: %d hits on the foot", behind ? 1 : 0, r.seen[Ev::PropHit]);
		if (!behind) { CHECK(r.seen[Ev::PropHit] == 0); }
	}
}

/** Whatever cannot be broken stops an arrow, and the arrow can be picked up in front of it. */
void Stops()
{
	struct Case { Boss who; PropKind kind; const char* name; };
	for (const Case c : {Case{Boss::Graftmother, PropKind::Root, "a root without light"}, Case{Boss::Lensmaker, PropKind::Reflector, "the reflector"}, Case{Boss::Lensmaker, PropKind::SunLamp, "the mast"}, Case{Boss::CopperHerdsman, PropKind::Beast, "a copper beast"}, Case{Boss::CaveListener, PropKind::Rubble, "a fallen stone"}})
	{
		for (const bool there : {true, false})
		{
			Range r(Weapon::HushBow);
			r.Meet(c.who, 900.f);
			r.F().pos = {600.f, 0.f, 0.f};
			if (c.kind == PropKind::Rubble) { Prop p; p.id = 991; p.kind = c.kind; p.pos = p.home = {}; p.radius = 78.f; p.height = 110.f; p.life = 1e9f; r.d.props.push_back(p); }
			int placed = 0;
			for (Prop& p : r.d.props) { const bool use = p.kind == c.kind && there && placed++ == 0; p.pos = p.home = use ? Vec3() : Vec3(4000.f + 300.f * static_cast<float>(p.id % 9), 3000.f, 0.f); if (use) { p.yaw = 0.f; p.hp = p.kind == PropKind::Beast ? 0.f : p.hp; } }
			Shot s = r.Before(r.F(), 0.f, Weapon::HushBow); s.pos = {-300.f, 0.f, 70.f}; s.vel = {5000.f, 0.f, 0.f}; s.ammo = Ammo::Arrow;
			const float hp = r.F().hp;
			r.d.shots.push_back(s);
			for (int i = 0; i < 20; ++i) { r.Calm(); r.F().vel = {}; r.F().pos = {600.f, 0.f, 0.f}; r.Tick(1.f / 120.f); }
			CHECKM((r.F().hp < hp) == !there, "%s", c.name);
			if (!there) { continue; }
			CHECKM(r.d.lodged.size() == 1 && r.d.lodged[0].foe < 0 && r.d.lodged[0].pos.x < 0.f && r.d.lodged[0].pos.z < 10.f, "%s keeps %zu", c.name, r.d.lodged.size());
		}
	}
	// The ball of a matchlock covers more than a meter in one step. It does not jump over what stands close in front of him.
	{
		Range r(Weapon::GateMusket);
		r.Meet(Boss::Graftmother, 900.f);
		for (Prop& p : r.d.props) { p.pos.x += 4000.f; p.home = p.pos; }
		Prop* p = r.First(PropKind::Root); p->pos = p->home = {-r.F().radius - 60.f, 0.f, 0.f}; p->open = true; p->hp = 40.f; r.d.delta.lit = 1; r.d.delta.passes = 1;
		for (const float off : {0.f, 40.f, 80.f, 110.f})
		{
			p = nullptr; for (Prop& q : r.d.props) { if (q.kind == PropKind::Root && q.pos.x < 1000.f) { p = &q; } }
			p->open = true; p->hp = 400.f; p->lastHit = 0;
			Shot s = r.Before(r.F(), 0.f, Weapon::GateMusket); s.pos = {-500.f - off, 0.f, 100.f}; s.vel = {14000.f, 0.f, 0.f};
			const float hp = r.F().hp;
			r.d.shots.push_back(s);
			for (int i = 0; i < 12; ++i) { r.Calm(); r.F().pos = {}; r.F().vel = {}; r.Tick(1.f / 120.f); }
			CHECKM(r.F().hp == hp && p->hp < 400.f, "from %.0f", D(off));
		}
	}
	// The gates: the water takes what does not go through the gap.
	for (const bool gap : {true, false})
	{
		Range r(Weapon::HushBow);
		r.Meet(Boss::LockWarden, 900.f);
		r.F().pos = {600.f, 0.f, 0.f};
		ReedFight::Lock k; k.mid = {}; k.yaw = 180.f; k.side = gap ? 0.f : 350.f; k.gap = 150.f; k.left = k.full = 5.f;
		r.d.reed.locks.assign(1, k); r.d.reed.stage = 2;
		for (const BossMove& m : GetBoss(Boss::LockWarden).moves) { if (std::strcmp(m.move.id, "lock_wheel") == 0) { r.F().act = Act::Attack; r.F().mv = &m.move; r.F().t = 0.f; r.F().hold = 9.f; } }
		Shot s = r.Before(r.F(), 0.f, Weapon::HushBow); s.pos = {-300.f, 0.f, 120.f}; s.vel = {5000.f, 0.f, 0.f}; s.ammo = Ammo::Arrow;
		const float hp = r.F().hp;
		r.d.shots.push_back(s);
		for (int i = 0; i < 24; ++i) { r.Tick(1.f / 120.f); }
		CHECKM((r.F().hp < hp) == gap, "gap %d", gap ? 1 : 0);
	}
}

/** He copies a shot like any other cut: one arrow, from his side. */
void Copies()
{
	Range r(Weapon::YewLongbow);
	r.Meet(Boss::Archivist, 900.f);
	r.d.invincible = true;
	r.LookAt(r.F()); r.Shoot(0.f, 0.3f);
	CHECK(!r.d.delta.last[0].strikes.empty() && r.d.delta.last[0].strikes[0].shape == Shape::Shot && r.d.delta.last[0].strikes.size() == 1);
	r.in.aim = false; r.d.delta.wait = 0.f;
	int copies = 0, his = 0; std::set<int> flew;
	bool was = false; float at = 0.f;
	for (int i = 0; i < 60 * 14; ++i)
	{
		r.F().cool = 99.f; r.d.hero.pos = {-900.f, 0.f, 0.f};
		r.Tick();
		const bool now = r.F().act == Act::Attack && r.F().mv && std::strcmp(r.F().mv->id, "arch_copy") == 0;
		copies += now && (!was || r.F().t < at); was = now; at = r.F().t;
		for (const Shot& s : r.d.shots) { if (!s.hero && flew.insert(s.id).second) { ++his; } }
	}
	CHECKM(copies == 3 && his == 3, "%d copies, %d arrows", copies, his);
}

/** The Listener goes by the ear. A bow is quiet at a distance, a matchlock never is, and a stone is heard where it falls. */
void Heard()
{
	const auto Ear = [](Weapon w, float off, bool stones) {
		Range r(w);
		r.Meet(Boss::CaveListener, off, 3000.f);
		r.d.reed.ear = {0.f, 60.f, 0.f}; r.d.reed.silent = 5.f;
		if (stones) { Prop p; p.id = 991; p.kind = PropKind::Rubble; p.pos = p.home = {-off + 200.f, 0.f, 0.f}; p.radius = 20.f; p.height = 20.f; p.life = 1e9f; r.d.props.push_back(p); }
		r.Look({-off + 900.f, 2500.f, 900.f});
		r.Shoot(0.f, 0.02f);
		return Dist2D(r.d.reed.ear, r.d.hero.pos) < 60.f;
	};
	CHECK(Ear(Weapon::HushBow, 450.f, false) && !Ear(Weapon::HushBow, 1500.f, false) && !Ear(Weapon::HushBow, 450.f, true));
	CHECK(Ear(Weapon::GateMusket, 450.f, false) && Ear(Weapon::GateMusket, 2500.f, false) && Ear(Weapon::GateMusket, 2500.f, true));
	// The noisy stone of the sling: it walks over there.
	Range r(Weapon::ShepherdsSling);
	r.Meet(Boss::CaveListener, 1400.f, 3000.f);
	r.d.quiver->lure = true; r.d.reed.silent = 5.f;
	r.Look({-200.f, 1300.f, 0.f}); r.Shoot(0.f, 1.2f);
	CHECKM(Dist2D(r.d.reed.ear, Vec3(-200.f, 1300.f, 0.f)) < 400.f && r.d.hero.hp > 99.f, "ear at %.0f %.0f", D(r.d.reed.ear.x), D(r.d.reed.ear.y));
	const float from = Dist2D(r.F().pos, r.d.reed.ear);
	r.in.aim = false;
	for (int i = 0; i < 60; ++i) { r.F().cool = 99.f; r.Tick(); }
	CHECKM(Dist2D(r.F().pos, Vec3(-200.f, 1300.f, 0.f)) < from - 150.f, "%.0f", D(from - Dist2D(r.F().pos, Vec3(-200.f, 1300.f, 0.f))));
}

// ---- What an archer gets out of it

struct Minute { float near_ = 1e9f, dealt = 0.f, taken = 0.f; int opened = 0, blows = 0; };
/** A minute with a longbow, arrows for nothing and no other thought than to stay `off` away from him, or as far as the arena lets her. */
Minute Spend(Boss who, float off, float arena, uint32_t seed)
{
	Range r(Weapon::YewLongbow, 99, seed);
	r.d.hero.pos = {-arena * 0.9f, 0.f, 0.f};
	r.d.StartBoss(who, {}, 180.f, {}, arena, false);
	Minute m;
	float hp = r.F().hp;
	for (int i = 0; i < 60 * 60; ++i)
	{
		Fighter& f = r.F();
		r.d.quiver->Of(Ammo::Arrow) = 99;
		const Vec3 away = Norm(Flat(r.d.hero.pos - f.pos), {1.f, 0.f, 0.f});
		const float gap = Dist2D(r.d.hero.pos, f.pos) - f.radius;
		m.near_ = std::min(m.near_, gap);
		// Back, and along the rim once there is no more back.
		Vec3 go = gap < off ? away : Vec3();
		if (gap < off && Len2D(r.d.hero.pos) > arena * 0.92f) { const Vec3 o = Norm(Flat(r.d.hero.pos)); Vec3 side(-o.y, o.x, 0.f); if (Dot(side, away) < 0.f) { side = side * -1.f; } go = side; }
		r.in.move = go; r.LookAt(f);
		r.in.aim = true; r.in.loose = r.d.hero.aim.pull < 1.f && r.d.hero.aim.recover <= 0.f;
		const float was = r.d.hero.hp;
		r.Tick();
		if (r.d.hero.hp < was) { m.taken += was - r.d.hero.hp; ++m.blows; }
		r.d.hero.hp = 100.f; if (r.d.hero.act == Act::Dead) { r.d.Rest(); }
		Fighter& g = r.F();
		if (g.hp < hp) { m.dealt += hp - g.hp; }
		g.hp = hp = g.maxHp * 0.8f;
	}
	m.opened = r.seen[Ev::Expose];
	return m;
}

/** The same minute with the sword, by somebody who answers four blows of five and knows his rule. */
Minute Fence(Boss who, float arena, uint32_t seed)
{
	Range r(Weapon::Refrain, 0, seed);
	r.reins = true; r.d.hero.pos = {-arena * 0.9f, 0.f, 0.f};
	r.d.StartBoss(who, {}, 180.f, {}, arena, false);
	Bot bot; bot.skill = 0.8f; bot.useSkills = false;
	Minute m;
	float hp = r.F().hp;
	for (int i = 0; i < 60 * 60; ++i)
	{
		bot.Think(r, 1.f / 60.f);
		const float was = r.d.hero.hp;
		r.Tick();
		if (r.d.hero.hp < was) { m.taken += was - r.d.hero.hp; ++m.blows; }
		r.d.hero.hp = 100.f; if (r.d.hero.act == Act::Dead) { r.d.Rest(); }
		Fighter& g = r.F();
		if (g.hp < hp) { m.dealt += hp - g.hp; }
		g.hp = hp = g.maxHp * 0.8f;
	}
	return m;
}

void Archers()
{
	World w; w.Build();
	int answered = 0;
	for (const Boss who : kTwelve)
	{
		const float arena = w.arenas[static_cast<int>(who)].radius;
		const Minute close = Spend(who, 800.f, arena, 3), sword = Fence(who, arena, 3);
		// Six minutes at the rim, because one alone is a throw of the dice. The ground is as wide as the one he really has.
		Minute rim; constexpr int kMinutes = 6;
		for (uint32_t seed = 3; seed < 3u + kMinutes; ++seed) { const Minute m = Spend(who, 9000.f, arena, seed); rim.blows += m.blows; rim.taken += m.taken; rim.dealt += m.dealt; rim.near_ = std::min(rim.near_, m.near_); }
		rim.blows /= kMinutes; rim.taken /= kMinutes; rim.dealt /= kMinutes;
		std::printf("  %-20s arena %4.0f  from the rim %5.0f, %2d blows for %4.0f, nearest %4.0f   from 8 m %5.0f, %2d blows   sword %5.0f, %2d blows\n", GetBoss(who).name, D(arena), D(rim.dealt), rim.blows, D(rim.taken), D(rim.near_), D(close.dealt), close.blows, D(sword.dealt), sword.blows);
		CHECKM(rim.blows >= 5 && rim.taken > 100.f, "%s: %d blows for %.0f in a minute at the rim", GetBoss(who).name, rim.blows, D(rim.taken));
		CHECKM(rim.dealt < sword.dealt * 0.7f, "%s: %.0f from the rim, %.0f with the sword", GetBoss(who).name, D(rim.dealt), D(sword.dealt));
		answered += rim.blows > 0;
	}
	CHECK(answered == 12);
}

// ---- (c) The same shot at every frame rate

void Rates()
{
	struct Sum { int events = 0, flew = 0, spent = 0, hits = 0; float hurt = 0.f; };
	const auto Volley = [](Weapon w, int fps, int off, bool awake) {
		Range r(w, 60);
		const int id = r.Post(Foe::Halberdier, 1100.f);
		if (awake) { r.Wake(); }
		const RangedDef& d = GetRanged(w);
		const float dt = 1.f / static_cast<float>(fps), cycle = 1.9f + 0.003f * static_cast<float>(off);
		const int had = d.ammo == Ammo::None ? 0 : r.d.quiver->Of(d.ammo);
		std::set<int> flew;
		float t = 0.f;
		for (int shot = 0; shot < 12; ++shot)
		{
			// The clock runs on, so that the release falls at another place of a step every time.
			const float from = static_cast<float>(shot) * cycle;
			for (; t < from + cycle; t += dt)
			{
				const float at = t - from;
				r.d.quiver->undone[static_cast<int>(w)] = 0; r.d.hero.awake = awake ? r.d.hero.awakeMax : r.d.hero.awake;
				r.LookAt(*r.d.Find(id));
				r.in.aim = true; r.in.loose = Pulls(d.style) ? at > 0.05f && at < 0.05f + d.raise + d.draw + 0.12f : at > 0.6f && at < 0.75f;
				r.Tick(dt);
				for (const Shot& s : r.d.shots) { flew.insert(s.id); }
			}
		}
		r.in.loose = false; r.Run(0.6f, dt);
		Sum s; s.events = r.seen[Ev::Loose]; s.flew = static_cast<int>(flew.size()); s.spent = d.ammo == Ammo::None ? s.events : had - r.d.quiver->Of(d.ammo); s.hurt = 9000.f - r.d.Find(id)->hp;
		for (const Event& e : r.log) { s.hits += e.type == Ev::Hit && e.a == id; }
		if (d.ammo == Ammo::Arrow || d.ammo == Ammo::Bolt || d.ammo == Ammo::Knife)
		{
			int all = r.d.quiver->Of(d.ammo); for (const Stuck& k : r.d.lodged) { all += k.ammo == d.ammo; }
			for (const ReedArms::Debt& b : r.d.reedArms.debts) { all += b.ammo == d.ammo; }
			CHECKM(all == had || r.seen[Ev::Pick] > 0, "%s at %d: %d of %d arrows are left in the world", GetWeapon(w).name, fps, all, had);
		}
		return s;
	};
	for (const Weapon w : {Weapon::StreetShortbow, Weapon::YewLongbow, Weapon::WatchCrossbow, Weapon::CourierKnives, Weapon::GateMusket, Weapon::HushBow, Weapon::LedgerBow})
	{
		for (const int fps : {30, 50, 60, 144})
		{
			for (int off = 0; off < 3; ++off)
			{
				const Sum s = Volley(w, fps, off, false);
				CHECKM(s.events == 12 && s.spent == 12 && s.flew == 12 && s.hits == 12, "%s at %d: %d loosed, %d spent, %d flew, %d hit", GetWeapon(w).name, fps, s.events, s.spent, s.flew, s.hits);
			}
		}
	}
	for (const int fps : {30, 50, 60, 144})
	{
		const Sum s = Volley(Weapon::LedgerBow, fps, 1, true);
		CHECKM(s.events == 12 && s.spent == 12 && s.flew == 36, "Debt at %d: %d loosed, %d spent, %d flew", fps, s.events, s.spent, s.flew);
	}
	// A tap that is shorter than a step of the rules. One frame at 144 is, and it is still one shot.
	for (const int fps : {30, 50, 60, 144, 240})
	{
		Range r(Weapon::WatchCrossbow, 60);
		const float dt = 1.f / static_cast<float>(fps);
		r.in.aim = true; r.Run(0.6f, dt);
		for (int i = 0; i < 20; ++i) { r.d.quiver->undone[static_cast<int>(Weapon::WatchCrossbow)] = 0; r.in.loose = true; r.Tick(dt); r.in.loose = false; r.Run(0.9f + 0.0011f * static_cast<float>(i), dt); }
		CHECKM(r.seen[Ev::Loose] == 20, "%d of 20 taps at %d", r.seen[Ev::Loose], fps);
	}
	// The trigger is let go while she reels, and pressed again before she has her aim back. That is a press.
	for (const int fps : {30, 60, 144})
	{
		Range r(Weapon::WatchCrossbow);
		const float dt = 1.f / static_cast<float>(fps);
		r.in.aim = true; r.Run(0.6f, dt); r.in.loose = true; r.Run(0.1f, dt);
		CHECK(r.seen[Ev::Loose] == 1);
		r.d.quiver->undone[static_cast<int>(Weapon::WatchCrossbow)] = 0;
		Strike hard; hard.damage = 5.f; hard.guard = 200.f; hard.flags = SF_Heavy | SF_Unblockable;
		r.d.Hit(hard, r.d.hero.pos + Vec3(100.f, 0.f, 0.f), nullptr); r.Tick(dt);
		CHECKM(r.d.hero.act != Act::Aim, "act %d", static_cast<int>(r.d.hero.act));
		r.in.loose = false; r.Run(0.1f, dt); r.d.quiver->undone[static_cast<int>(Weapon::WatchCrossbow)] = 0;
		r.in.loose = true; r.Run(2.5f, dt);
		CHECKM(r.seen[Ev::Loose] == 2, "%d shots at %d", r.seen[Ev::Loose], fps);
	}
	// Soldiers: one ball to a report, whatever the frame rate, and about as many reports.
	int least = 1000, most = 0;
	for (const int fps : {30, 50, 60, 144})
	{
		Range r(Weapon::HushBow);
		r.d.invincible = true;
		const int id = r.d.AddFoe(Foe::Musketeer, {1200.f, 0.f, 0.f}, 180.f, 7);
		std::set<int> flew;
		for (int i = 0; i < fps * 60; ++i) { Fighter* f = r.d.Find(id); f->aware = true; r.d.hero.pos = {}; r.Tick(1.f / static_cast<float>(fps)); for (const Shot& s : r.d.shots) { if (!s.hero) { flew.insert(s.id); } } }
		int reports = 0; for (const Event& e : r.log) { reports += e.type == Ev::Report && e.a < 0; }
		CHECKM(reports > 3 && static_cast<int>(flew.size()) == reports, "a musketeer at %d: %zu balls, %d reports", fps, flew.size(), reports);
		least = std::min(least, reports); most = std::max(most, reports);
	}
	CHECKM(most - least <= 2, "%d to %d reports in a minute", least, most);
	// What they loose: the same number at every rate, one to a barrel and as many as the book says from a guardian.
	const auto Theirs = [](int fps, Boss who, const char* id) {
		Range r(Weapon::HushBow);
		r.d.invincible = true;
		r.Meet(who, 900.f);
		const Move* m = nullptr; for (const BossMove& b : GetBoss(who).moves) { if (std::strcmp(b.move.id, id) == 0) { m = &b.move; } }
		int want = 0; for (const Strike& s : m->strikes) { want += s.shape == Shape::Shot ? std::max(1, s.shots) : 0; }
		std::set<int> flew;
		int rounds = 0;
		for (int k = 0; k < 6; ++k)
		{
			Fighter& f = r.F(); f.act = Act::Attack; f.mv = m; f.t = 0.f; f.serial = 0x60000000u + static_cast<uint32_t>(k); ++rounds;
			for (float t = 0.f; t < m->total + 0.0317f * static_cast<float>(k); t += 1.f / static_cast<float>(fps)) { r.F().cool = 99.f; r.Tick(1.f / static_cast<float>(fps)); for (const Shot& s : r.d.shots) { if (!s.hero) { flew.insert(s.id); } } }
		}
		CHECKM(who == Boss::SandAuditor || (want > 0 && static_cast<int>(flew.size()) == want * rounds), "%s at %d: %zu for %d", id, fps, flew.size(), want * rounds);
		return static_cast<int>(flew.size());
	};
	std::set<std::string> seen;
	for (int b = 0; b < kBosses; ++b)
	{
		for (const BossMove& m : GetBoss(static_cast<Boss>(b)).moves)
		{
			bool shoots = false; for (const Strike& s : m.move.strikes) { shoots = shoots || s.shape == Shape::Shot; }
			if (!shoots || m.weight <= 0.f || static_cast<Boss>(b) == Boss::MothOracle || seen.size() >= 12) { continue; }
			std::set<int> counts;
			for (const int fps : {30, 50, 60, 144}) { counts.insert(Theirs(fps, static_cast<Boss>(b), m.move.id)); }
			CHECKM(counts.size() == 1, "%s", m.move.id);
			seen.insert(m.move.id);
		}
	}
	CHECKM(seen.size() >= 3, "%zu volleys", seen.size());
}

// ---- (d) A fight that starts over

void Starts()
{
	{ // What was loosed before he drew his weapon does not count, and it is not lost. She keeps her aim.
		Range r(Weapon::HushBow);
		r.d.hero.pos = {-900.f, 0.f, 0.f};
		r.Look({0.f, 0.f, 120.f}); r.in.aim = r.in.loose = true; r.Run(0.9f); r.in.loose = false; r.Run(0.07f);
		CHECK(r.d.shots.size() == 1);
		r.in.loose = true; r.Run(0.10f);
		r.d.StartBoss(Boss::ReefKnight, {}, 180.f, {}, 1500.f, false);
		const float hp = r.F().hp;
		CHECK(r.d.shots.empty() || r.d.shots[0].life <= 0.f);
		CHECK(r.d.hero.act == Act::Aim);
		for (int i = 0; i < 20; ++i) { r.Calm(); r.Tick(); }
		CHECKM(r.F().hp == hp && r.All() == 30 && r.d.lodged.size() == 1 && r.d.lodged[0].pos.z < 10.f, "%d arrows", r.All());
	}
	// Broken off with a string drawn, a barrel half loaded and an arrow in the air.
	for (const Weapon w : {Weapon::YewLongbow, Weapon::GateMusket, Weapon::WatchCrossbow, Weapon::HushBow, Weapon::LedgerBow})
	{
		Range r(w);
		r.Meet(Boss::WaxNotary, 1000.f); r.d.invincible = true;
		const RangedDef& d = GetRanged(w);
		const int had = r.d.quiver->Of(d.ammo), i = static_cast<int>(w);
		if (IsTrophy(w)) { r.Wake(); }
		for (int k = 0; k < 3; ++k) { r.Look({900.f, k * 700.f - 700.f, 150.f}); r.d.quiver->undone[i] = 0; r.Shoot(0.f, 0.02f); }
		if (d.stages > 0) { r.in.loose = false; r.in.reload = true; r.Run(0.5f); } else { r.in.loose = true; r.Run(0.5f); }
		CHECKM(r.d.hero.act == Act::Aim || r.d.hero.act == Act::Reload, "%s: act %d", GetWeapon(w).name, static_cast<int>(r.d.hero.act));
		CHECKM(r.d.quiver->Of(d.ammo) < had, "%s", GetWeapon(w).name);
		r.in.loose = true; r.Tick();
		r.d.EndBoss();
		const AimState& a = r.d.hero.aim;
		CHECKM(r.d.hero.act == Act::Free && a.pull == 0.f && a.steady == 0.f && a.recover == 0.f && a.away == 0.f, "%s", GetWeapon(w).name);
		CHECKM(r.d.shots.empty() && r.d.later.empty() && r.d.lodged.empty() && r.d.reedArms.debts.empty() && r.d.hero.awake <= 0.f, "%s: %zu in the air, %zu lie about", GetWeapon(w).name, r.d.shots.size(), r.d.lodged.size());
		CHECKM(r.d.quiver->Of(d.ammo) == had && r.d.quiver->undone[i] == 0, "%s: %d of %d, %d to load", GetWeapon(w).name, r.d.quiver->Of(d.ammo), had, r.d.quiver->undone[i]);
		// The trigger is still down from before. The next fight does not begin with a shot.
		const int shots = r.seen[Ev::Loose];
		r.d.StartBoss(Boss::WaxNotary, {}, 180.f, {}, 1500.f, false);
		r.in.aim = r.in.loose = true; r.Run(1.6f);
		CHECKM(r.seen[Ev::Loose] == shots && a.pull == 0.f, "%s: it went off, pull %.2f", GetWeapon(w).name, D(a.pull));
		r.in.loose = false; r.Run(0.1f); r.d.hero.hp = 100.f; r.d.invincible = true;
		if (r.d.hero.act != Act::Dead) { r.Calm(); r.LookAt(r.F()); r.Shoot(0.f, 0.3f); r.in.aim = true; r.Shoot(0.f, 0.3f); CHECKM(r.seen[Ev::Loose] > shots, "%s: she cannot shoot any more", GetWeapon(w).name); }
	}
	// The arrow that ends it is one arrow, and what is still in the air falls down.
	for (const Weapon w : {Weapon::YewLongbow, Weapon::LedgerBow, Weapon::WatchCrossbow})
	{
		Range r(w);
		r.Meet(Boss::SandAuditor, 900.f);
		Shot extra = r.Before(r.F(), 0.f, w); extra.pos = {-500.f, 900.f, 300.f}; extra.vel = {900.f, 0.f, 0.f}; extra.ammo = GetRanged(w).ammo; extra.life = 5.f;
		Shot his; his.id = 5; his.pos = {0.f, -500.f, 100.f}; his.vel = {0.f, -300.f, 0.f}; his.life = 9.f; his.damage = 5.f;
		r.d.quiver->Of(extra.ammo) -= 1; r.d.shots.push_back(extra); r.d.shots.push_back(his);
		r.F().hp = 1.f; r.pin = true;
		r.LookAt(r.F()); r.Shoot(0.f, 0.6f);
		CHECKM(!r.d.boss.Active() && r.d.shots.empty(), "%s: %zu still fly", GetWeapon(w).name, r.d.shots.size());
		int all = r.d.quiver->Of(extra.ammo); for (const Stuck& k : r.d.lodged) { all += k.ammo == extra.ammo; }
		int in = 0; for (const Stuck& k : r.d.lodged) { in += k.foe >= 0; }
		CHECKM(all == 30 && r.d.lodged.size() == 2 && in == 1, "%s: %d arrows, %zu to be found, %d of them in him", GetWeapon(w).name, all, r.d.lodged.size(), in);
	}
}

/** The same in the whole game, by her keys: she falls, she comes back; she saves in the middle and loads. */
void Again()
{
	for (const Weapon w : {Weapon::YewLongbow, Weapon::GateMusket})
	{
		Rig r; r.Lend(Boss::SandAuditor);
		Game& g = r.g;
		const RangedDef& d = GetRanged(w);
		const int i = static_cast<int>(w);
		g.prog.arms.set(static_cast<size_t>(w)); g.prog.ranged = g.duel.hero.ranged = w; g.prog.quiver.Of(d.ammo) = 12;
		const Arena& a = r.world.arenas[static_cast<int>(Boss::SandAuditor)];
		const auto Enter = [&] { r.Teleport(a.gate, DirYaw(a.pos - a.gate)); for (int k = 0; k < 900 && !g.duel.boss.Active(); ++k) { Pad p; p.move = Norm(Flat(a.pos - g.stride.pos)); r.Tick(p); } return g.duel.boss.Active(); };
		const auto Fire = [&](int shots) {
			int n = 0;
			for (int k = 0; k < 60 * 30 && n < shots; ++k)
			{
				g.duel.hero.hp = 100.f; g.duel.quiver->undone[i] = 0;
				Pad p; p.guard = true;
				const bool pull = Pulls(d.style);
				p.lightHeld = pull ? g.duel.hero.aim.pull < 1.f && g.duel.hero.aim.recover <= 0.f : g.duel.hero.aim.recover <= 0.f && k % 40 > 30;
				const int had = g.prog.quiver.Of(d.ammo);
				r.Tick(p);
				n += had > g.prog.quiver.Of(d.ammo) ? had - g.prog.quiver.Of(d.ammo) : 0;
			}
			return n;
		};
		CHECKM(Enter(), "%s", GetWeapon(w).name);
		Pad draw; draw.ranged = true; r.Tick(draw); r.Run(0.5f);
		CHECK(g.duel.hero.Current() == w);
		const int spent = Fire(3);
		CHECKM(spent == 3 && g.prog.quiver.Of(d.ammo) <= 12 - 1, "%s: %d spent, %d left", GetWeapon(w).name, spent, g.prog.quiver.Of(d.ammo));
		const int left = g.prog.quiver.Of(d.ammo);

		// Saved in the middle of it. The file knows nothing of the fight, and the fight nothing of the file.
		const std::string text = g.SaveText();
		CHECK(g.prog.quiver.Of(d.ammo) == left && g.duel.boss.Active());
		if (d.stages > 0) { g.duel.quiver->undone[i] = d.stages; }
		Pad hold; hold.guard = hold.lightHeld = true;
		for (int k = 0; k < 30; ++k) { g.duel.hero.hp = 100.f; r.Tick(hold); }
		// She falls with the string drawn or the rod in the barrel, and both keys stay down.
		g.duel.hero.hp = 0.5f; g.duel.invincible = false;
		for (int k = 0; k < 60 * 40 && g.phase == Phase::Play; ++k) { g.duel.hero.hp = std::min(g.duel.hero.hp, 0.5f); Pad p; p.move = Norm(Flat(a.pos - g.stride.pos)); r.Tick(p); }
		CHECKM(g.phase == Phase::Dead, "%s: she does not fall", GetWeapon(w).name);
		for (int k = 0; k < 60 * 12 && g.phase != Phase::Play; ++k) { r.Tick(hold); }
		const AimState& s = g.duel.hero.aim;
		CHECKM(g.phase == Phase::Play && g.prog.quiver.Of(d.ammo) == 12 && g.prog.quiver.undone[i] == 0, "%s: %d of 12 in the pouch, %d to load", GetWeapon(w).name, g.prog.quiver.Of(d.ammo), g.prog.quiver.undone[i]);
		CHECKM(g.duel.shots.empty() && g.duel.lodged.empty() && s.pull == 0.f, "%s: pull %.2f", GetWeapon(w).name, D(s.pull));
		const int before = g.prog.quiver.Of(d.ammo);
		for (int k = 0; k < 90; ++k) { r.Tick(hold); }
		CHECKM(g.prog.quiver.Of(d.ammo) == before && s.pull == 0.f, "%s: a key held since before fired", GetWeapon(w).name);
		CHECKM(Enter() && g.duel.shots.empty(), "%s", GetWeapon(w).name);

		// Loaded: the pouch as it was when he drew, nothing drawn, nothing in the air.
		if (d.stages > 0) { g.duel.quiver->undone[i] = 1; }
		for (int k = 0; k < 20; ++k) { g.duel.hero.hp = 100.f; r.Tick(hold); }
		std::string err;
		CHECKM(g.LoadGame(text, "", err), "%s", err.c_str());
		r.Run(0.1f);
		CHECKM(g.prog.quiver.Of(d.ammo) == 12 && g.prog.quiver.undone[i] == 0 && !g.duel.boss.Active() && g.duel.shots.empty() && g.duel.lodged.empty() && s.pull == 0.f && g.duel.hero.act == Act::Free && g.duel.hero.ranged == w, "%s: %d of 12, act %d, pull %.2f", GetWeapon(w).name, g.prog.quiver.Of(d.ammo), static_cast<int>(g.duel.hero.act), D(s.pull));
	}
}
} // namespace

int main()
{
	Families(); Debt(); Collect(); Lessons(); Rain(); Beams();
	Wards(); Reach(); Chased(); Things(); Stops(); Copies(); Heard();
	Archers(); Rates(); Starts(); Again();
	return Done("shots");
}
