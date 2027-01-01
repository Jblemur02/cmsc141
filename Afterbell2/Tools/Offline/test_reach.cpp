// The path of Reach: its ten abilities and its three stats, each played with and without the skill through the same buttons, with every weapon that flies.
#include "cases.h"
#include <array>
using namespace ab;

namespace
{
double D(float v) { return static_cast<double>(v); }
std::vector<Weapon> All() { std::vector<Weapon> v; for (int i = 0; i < kWeapons; ++i) { if (IsRanged(static_cast<Weapon>(i))) { v.push_back(static_cast<Weapon>(i)); } } return v; }
const char* Name(Weapon w) { return GetWeapon(w).name; }
Style Of(Weapon w) { return GetRanged(w).style; }
bool Blade(Weapon w) { return Of(w) == Style::Thrown || Of(w) == Style::Chakram; }

/** Ren with one ranged weapon up, and an eye that can be pointed at things. */
struct Range : Case
{
	float frame = 1.f / 60.f;
	Range(Weapon w, std::initializer_list<Ability> have = {}, Stat stat = Stat::Count) : Case(have, stat)
	{
		reins = false;
		d.hero.slots[0] = d.hero.slots[1] = Weapon::Refrain;
		d.hero.ranged = w; d.hero.drawn = true; d.hero.hp = 100.f;
		for (int i = 0; i < kAmmos; ++i) { d.bag.count[i] = std::max(1, d.Room(static_cast<Ammo>(i)) / 2); }
	}
	const RangedDef& Def() const { return GetRanged(d.hero.Current()); }
	Vec3 Hand() const { return d.hero.pos + Vec3(0.f, 0.f, in.mounted ? 232.f : in.crouched ? 92.f : 140.f) + YawRight(in.aimYaw) * 14.f + YawDir(in.aimYaw) * 52.f; }
	void Look(const Vec3& at) { for (int i = 0; i < 3; ++i) { const Vec3 to = at - (Len(in.eye) > 1.f ? in.eye : Hand()); in.aimYaw = DirYaw(to); in.aimPitch = std::atan2(to.z, Len2D(to)) / kDeg; } }
	/** Somebody who stays where he is, so that only the flight is measured. */
	int Hold(Foe k, float x, float y = 0.f, bool aware = true) { const int id = Put(k, x, y, aware); held.push_back({id, d.Find(id)->pos}); return id; }
	std::vector<std::pair<int, Vec3>> held;
	void Step() { Tick(frame); for (const auto& h : held) { if (Fighter* f = d.Find(h.first)) { f->pos = h.second; f->yaw = DirYaw(Flat(d.hero.pos - f->pos)); } } }
	void Go(float seconds) { for (float t = 0.f; t < seconds - 1e-4f; t += frame) { Step(); } }
	/** Aims at a point, pulls as far as it goes, waits and lets go. */
	void Shoot(const Vec3& at, float settle = 0.f)
	{
		in.aim = true; Look(at);
		if (Pulls(Def().style)) { in.loose = true; Go(Def().raise + Def().draw + 0.06f + settle); Look(at); in.loose = false; Go(0.04f); }
		else { Go(Def().raise + 0.06f + settle); Look(at); in.loose = true; Go(0.04f); in.loose = false; Go(Def().draw + 0.03f); }
	}
	int Ammunition() const { return d.quiver->Of(Def().ammo); }
	int Cues(ReachCue c) const { int n = 0; for (const Event& e : log) { n += e.type == Ev::Reach && e.a == static_cast<int>(c) ? 1 : 0; } return n; }
	const Shot* Flying() const { for (const Shot& s : d.shots) { if (s.hero && s.arm != Weapon::Count && !s.echo) { return &s; } } return nullptr; }
	ReachSpot& Hang(SpotKind k, const Vec3& at, float radius) { ReachSpot s; s.kind = k; s.id = static_cast<int>(d.spots.size()); s.pos = at; s.radius = radius; d.spots.push_back(s); if (k != SpotKind::Plate && k != SpotKind::Latch) { d.hung.push_back(at); } return d.spots.back(); }
	int Struck(SpotKind k) const { int n = 0; for (const ReachHit& h : d.spotHits) { n += h.kind == k ? 1 : 0; } return n; }
	void Wall(const Vec3& lo, const Vec3& hi) { world.boxes.push_back({lo, hi}); }
};

void Table()
{
	for (int i = static_cast<int>(Ability::SightLine); i <= static_cast<int>(Ability::ClearLane); ++i) { CHECKM(Acts(static_cast<Ability>(i)), "ability %d says that it does nothing", i); }
	CHECK(Acts(static_cast<Ability>(0)) && Acts(static_cast<Ability>(static_cast<int>(Ability::FieldKit) - 1)));
	CHECKM(All().size() == 44, "%zu weapons fly", All().size());
}

// --- Sight Line -------------------------------------------------------------------------------------------------------
void Sight()
{
	for (const Weapon w : All())
	{
		// He walks sideways all the time. Without the skill that never comes to rest.
		const auto Walks = [&](bool has, float fps, float hold) { Range r = has ? Range(w, {Ability::SightLine}) : Range(w); r.frame = 1.f / fps; r.in.move = {0.f, 0.6f, 0.f}; r.in.aim = true; r.in.loose = Pulls(Of(w)); r.Go(hold); return r.d.hero.aim; };
		const float hold = GetRanged(w).raise + std::max(GetRanged(w).draw, kLineUp) + 0.1f;
		const AimState off = Walks(false, 60.f, hold), on = Walks(true, 60.f, hold), brief = Walks(true, 60.f, GetRanged(w).raise + 0.3f);
		CHECKM(off.steady < 0.6f && on.steady >= kLined - 0.001f, "%s: steady %.2f without and %.2f with", Name(w), D(off.steady), D(on.steady));
		CHECKM(brief.held < kLineUp && (brief.steady < 0.6f || GetRanged(w).settle < 0.3f), "%s is steady after a glance: %.2f", Name(w), D(brief.steady));
		const AimState a = Walks(true, 30.f, hold), b = Walks(true, 144.f, hold);
		CHECKM(a.steady >= kLined - 0.001f && b.steady >= kLined - 0.001f && std::fabs(a.spread - b.spread) < 0.25f, "%s: spread %.2f at 30 and %.2f at 144", Name(w), D(a.spread), D(b.spread));
	}
	// It is for the next shot only, it closes the reticle, and looking away loses it.
	Range r(Weapon::StreetShortbow, {Ability::SightLine}), n(Weapon::StreetShortbow);
	r.in.move = n.in.move = {0.f, 0.6f, 0.f};
	r.in.aim = n.in.aim = true; r.in.loose = n.in.loose = true; r.Go(1.4f); n.Go(1.4f);
	CHECKM(r.d.hero.aim.spread < n.d.hero.aim.spread * 0.6f && r.Cues(ReachCue::Lined) == 1 && n.Cues(ReachCue::Lined) == 0, "%.2f and %.2f degrees", D(r.d.hero.aim.spread), D(n.d.hero.aim.spread));
	r.in.loose = false; r.Go(0.05f);
	CHECK(r.Flying() && r.Flying()->prime && r.d.hero.aim.held < 0.2f);
	r.Go(0.9f); CHECK(r.d.hero.aim.held >= kLineUp); r.in.aim = false; r.Go(0.3f); CHECK(r.d.hero.aim.held <= 0.f);
}

// --- Pinpoint ---------------------------------------------------------------------------------------------------------
Vec3 BuckleOf(const Fighter& f) { return f.pos + YawDir(f.yaw) * (f.radius * 0.8f) + YawRight(f.yaw) * -12.f + Vec3(0.f, 0.f, f.height * 0.74f); }
void Pins()
{
	int tried = 0;
	for (const Weapon w : All())
	{
		if (w == Weapon::LedgerBow) { continue; }      // writes its arrows down instead of landing them one by one
		float bare[3] = {}, took[3] = {};
		for (int k = 0; k < 3; ++k)
		{
			Range r = k == 0 ? Range(w) : Range(w, {Ability::Pinpoint});
			const int id = r.Hold(Foe::Bulwark, std::min(700.f, GetRanged(w).reach * 0.7f));
			Fighter& f = r.At(id); f.hp = f.maxHp = 5000.f; f.guard = f.maxGuard = 5000.f;
			r.Shoot(k == 2 ? f.pos + Vec3(0.f, 0.f, 78.f) : BuckleOf(f), 1.0f);
			for (float t = 0.f; t < 0.6f; t += r.frame) { r.Step(); bare[k] = std::max(bare[k], r.At(id).bare); }
			took[k] = 5000.f - r.At(id).hp;
		}
		if (w == Weapon::Broadside) { CHECK(bare[0] < bare[1] - 1.f); ++tried; continue; }      // its own bolt pulls a shield down for a while
		const bool heavy = Of(w) == Style::Musket || Of(w) == Style::Greatbow;
		CHECKM(bare[0] < 1.f && bare[1] > 3.f && bare[2] < 1.f, "%s on the buckle: %.1f s bare without, %.1f with, %.1f below it", Name(w), D(bare[0]), D(bare[1]), D(bare[2]));
		if (!heavy) { CHECKM(took[1] > took[0] * 1.2f, "%s takes %.1f and %.1f", Name(w), D(took[0]), D(took[1])); }
		++tried;
	}
	CHECK(tried == 43);
	// What follows from the front lands on him as from behind, a blade as well, until he has it strapped again.
	float cut[2] = {};
	for (const bool has : {false, true})
	{
		Range r = has ? Range(Weapon::StreetShortbow, {Ability::Pinpoint}) : Range(Weapon::StreetShortbow);
		const int id = r.Hold(Foe::Bulwark, 420.f);
		Fighter& f = r.At(id); f.hp = f.maxHp = 5000.f; f.guard = f.maxGuard = 5000.f;
		r.Shoot(BuckleOf(f), 0.5f); r.Go(0.4f); r.held.clear();
		r.in = HeroInput(); r.in.lock = id; r.d.hero.drawn = false; r.d.hero.pos = r.At(id).pos - Vec3(150.f, 0.f, 0.f); r.Go(0.3f);
		const float hp = r.At(id).hp; r.in.light = true; r.Go(0.6f); cut[has ? 1 : 0] = hp - r.At(id).hp;
		if (has) { r.Go(5.f); CHECK(r.At(id).bare <= 0.f); }
	}
	CHECKM(cut[1] > cut[0] * 1.8f, "a cut from the front: %.1f and %.1f", D(cut[0]), D(cut[1]));
	{ // Somebody with the duty of a shield counts, somebody without one does not, and a guard who has seen nothing is not beaten by it.
		Range r(Weapon::StreetShortbow, {Ability::Pinpoint}); const int id = r.Hold(Foe::Watchman, 600.f); r.At(id).hp = r.At(id).maxHp = 900.f; r.Shoot(BuckleOf(r.At(id)), 0.4f); r.Go(0.4f); CHECK(r.Cues(ReachCue::Buckle) == 0);
		Range q(Weapon::StreetShortbow, {Ability::Pinpoint}); const int b = q.Hold(Foe::Bulwark, 600.f, 0.f, false); q.in.seen = 0.f; q.Shoot(BuckleOf(q.At(b)), 0.4f); q.Go(0.4f); CHECK(q.At(b).Alive() && q.Cues(ReachCue::Buckle) == 1); }
}

// --- Shallow Arc --------------------------------------------------------------------------------------------------------
void Over()
{
	for (const Weapon w : All())
	{
		// A parapet at his chest, somebody close behind it, and the eye above and behind Ren as the camera has it.
		const auto Throw = [&](bool has, float high, float fps, bool crouch) {
			Range r = has ? Range(w, {Ability::ShallowArc}) : Range(w);
			r.frame = 1.f / fps; r.in.crouched = crouch; r.in.eye = {-60.f, 45.f, 205.f};
			r.Wall({480.f, -300.f, 0.f}, {510.f, 300.f, high});
			const int id = r.Hold(Foe::Watchman, 640.f); r.At(id).hp = r.At(id).maxHp = 5000.f;
			const Vec3 chest = r.At(id).pos + Vec3(0.f, 0.f, 118.f);
			r.in.aim = true; r.Look(chest); r.Go(GetRanged(w).raise + 0.1f);
			const std::string hint = r.d.foresight.hint;
			r.Shoot(chest, 0.3f);
			r.Go(1.2f);
			return std::make_pair(5000.f - r.At(id).hp, hint); };
		// Black Glass has a shadow that finds its own way round a wall.
		const float off = Throw(false, 138.f, 60.f, true).first, on = Throw(true, 138.f, 60.f, true).first, round = w == Weapon::BlackGlass ? 6.f : 0.f;
		const std::string says = Throw(true, 138.f, 60.f, true).second;
		if (!Blade(w)) { CHECKM(says != "Over the cover", "%s is no blade", Name(w)); continue; }
		CHECKM(says == "Over the cover", "%s says '%s'", Name(w), says.c_str());
		CHECKM(off <= round && on > off + 2.f, "%s over the parapet: %.1f without and %.1f with", Name(w), D(off), D(on));
		for (const float fps : {30.f, 144.f}) { const float again = Throw(true, 138.f, fps, true).first; CHECKM(std::fabs(again - on) < on * 0.35f, "%s: %.1f at %.0f and %.1f at 60", Name(w), D(again), D(fps), D(on)); }
		CHECKM(Throw(true, 380.f, 60.f, true).first <= round, "%s goes over a house", Name(w));
	}
}

// --- Return Flight -------------------------------------------------------------------------------------------------------
void Back()
{
	int tried = 0, called = 0;
	for (const Weapon w : All())
	{
		if (Of(w) != Style::Thrown) { continue; }
		++tried;
		for (const bool has : {false, true})
		{
			for (const float fps : {30.f, 60.f, 144.f})
			{
				Range r = has ? Range(w, {Ability::ReturnFlight}) : Range(w);
				r.frame = 1.f / fps;
				r.Wall({900.f, -600.f, 0.f}, {940.f, 600.f, 500.f});
				r.Shoot({900.f, 0.f, 150.f}, 0.2f); r.in.aim = false; r.Go(0.8f);
				const int left = r.Ammunition();
				const size_t lies = r.d.lodged.size();
				if (lies == 0) { if (has && fps > 59.f && fps < 61.f) { std::printf("  %s leaves nothing in the wall to call back\n", Name(w)); } continue; }
				++called;
				// Somebody walks into the line meanwhile.
				const int id = r.Hold(Foe::Watchman, 450.f); Fighter& f = r.At(id); f.hp = f.maxHp = 900.f; f.guard = f.maxGuard = 900.f;
				r.in.reload = true; r.Tick(r.frame); r.Go(1.2f);
				CHECKM(r.Ammunition() == left + (has ? 1 : 0) && r.d.lodged.size() == lies - (has ? 1u : 0u), "%s at %.0f: %d of %d in the pouch, %zu of %zu in the wall", Name(w), D(fps), r.Ammunition(), left, r.d.lodged.size(), lies);
				CHECKM(has == (r.At(id).hp < 899.f), "%s: %.1f left on the way", Name(w), D(r.At(id).hp));
			}
		}
	}
	CHECKM(tried >= 4 && called >= (tried - 1) * 6, "%d thrown weapons, %d throws", tried, called);
	{ // One at a time, the last one first, and never one that hit somebody.
		Range r(Weapon::CourierKnives, {Ability::ReturnFlight});
		r.Wall({1500.f, -900.f, 0.f}, {1540.f, 900.f, 500.f});
		const int id = r.Put(Foe::Dummy, 700.f), had = r.Ammunition();
		r.Shoot(r.At(id).pos + Vec3(0.f, 0.f, 110.f), 0.2f); r.Go(0.5f); CHECK(r.d.lodged.size() == 1);
		r.in.reload = true; r.Tick(); r.Go(0.8f); CHECK(r.d.lodged.size() == 1 && r.Cues(ReachCue::Call) == 0);
		r.Shoot({1500.f, 500.f, 150.f}, 0.2f); r.Go(0.6f); r.Shoot({1500.f, -500.f, 150.f}, 0.2f); r.Go(0.7f); CHECKM(r.d.lodged.size() == 3, "%zu", r.d.lodged.size());
		r.in.reload = true; r.Tick(); r.Tick(); r.in.reload = true; r.Tick(); CHECKM(r.Cues(ReachCue::Call) == 1, "%d", r.Cues(ReachCue::Call));
		r.Go(1.2f); CHECK(r.d.lodged.size() == 2 && r.Ammunition() == had - 2);
		r.in.reload = true; r.Tick(); r.Go(1.2f); CHECK(r.d.lodged.size() == 1 && r.Ammunition() == had - 1); }
}

// --- Bell Ringer and Cut Cord ---------------------------------------------------------------------------------------------
void Hung()
{
	for (const Weapon w : All())
	{
		const float far_ = std::min(GetRanged(w).reach * 0.8f, 1400.f);
		for (const bool has : {false, true})
		{
			Range r = has ? Range(w, {Ability::BellRinger}) : Range(w);
			r.Hang(SpotKind::Bell, {far_, 0.f, 260.f}, 70.f);
			const int id = r.Put(Foe::Watchman, far_ + 900.f, 900.f, false); r.At(id).yaw = 0.f; r.At(id).mind = Mind::Calm;
			r.in.seen = 0.f;
			r.Shoot({far_, 0.f, 260.f}, 0.5f); r.Go(0.8f);
			const Fighter& f = r.At(id);
			CHECKM((r.Struck(SpotKind::Bell) >= 1) == has, "%s strikes the bell %d times", Name(w), r.Struck(SpotKind::Bell));
			if (has) { r.Go(2.f); CHECKM(f.mind != Mind::Calm && !f.aware && Dist2D(f.lead, {far_, 0.f, 0.f}) < 200.f && f.baited, "%s: nobody goes to the bell", Name(w)); }
		}
		for (const bool has : {false, true})
		{
			Range r = has ? Range(w, {Ability::CutCord}) : Range(w);
			r.Hang(SpotKind::Tie, {far_, 0.f, 430.f}, 24.f);
			r.Shoot({far_, 0.f, 430.f}, 1.2f); r.Go(0.8f);
			CHECKM(r.Struck(SpotKind::Tie) == (has ? 1 : 0), "%s cuts the tie %d times", Name(w), r.Struck(SpotKind::Tie));
		}
	}
	{ // A search that has begun goes to the bell first.
		Range r(Weapon::StreetShortbow, {Ability::BellRinger}); r.Hang(SpotKind::Bell, {1000.f, 1000.f, 260.f}, 70.f);
		const int id = r.Put(Foe::Watchman, 1600.f, -800.f, false); Fighter& f = r.At(id); f.mind = Mind::Search; f.doubt = 0.8f; f.lead = f.goal = {600.f, -700.f, 0.f}; r.in.seen = 0.f;
		r.Shoot({1000.f, 1000.f, 260.f}, 0.3f); r.Go(6.f);
		CHECKM(Dist2D(f.pos, {1000.f, 1000.f, 0.f}) < 1100.f && !f.aware, "he searches %.0f cm from the bell", D(Dist2D(f.pos, {1000.f, 1000.f, 0.f}))); }
	{ // Beside the tie is not enough.
		Range r(Weapon::StreetShortbow, {Ability::CutCord}); r.Hang(SpotKind::Tie, {900.f, 0.f, 430.f}, 24.f); r.Shoot({900.f, 90.f, 430.f}, 0.8f); r.Go(0.6f); CHECK(r.Struck(SpotKind::Tie) == 0); }
}

// --- Volley Step -----------------------------------------------------------------------------------------------------------
void Steps()
{
	for (const Weapon w : All())
	{
		float gone[2] = {};
		for (const bool has : {false, true})
		{
			Range r = has ? Range(w, {Ability::VolleyStep}) : Range(w);
			r.in.aimYaw = 0.f; r.in.move = {-1.f, 0.f, 0.f}; r.in.dodge = true; r.Tick(); r.in.move = {};
			r.Go(0.34f); r.in.aim = true; r.in.loose = true;
			r.Go(GetRanged(w).raise + GetRanged(w).draw + 0.12f);
			if (!Pulls(Of(w))) { r.in.loose = false; r.Go(0.02f); }
			const float y = r.d.hero.pos.y; size_t n = r.log.size();
			r.in.move = {0.f, 1.f, 0.f}; r.in.loose = false;
			if (Pulls(Of(w))) { r.Go(0.45f); gone[has ? 1 : 0] = r.d.hero.pos.y - y; }
			else
			{
				// A weapon without a string has already fired while he stood. The next dodge, and now with the step asked for.
				r.in.move = {}; r.Go(2.f); r.d.bag.undone[static_cast<int>(w)] = 0;
				r.in.move = {-1.f, 0.f, 0.f}; r.in.dodge = true; r.Tick(); r.d.hero.aim.away = 0.f;
				r.Go(0.34f); r.d.bag.undone[static_cast<int>(w)] = 0; r.in.move = {0.f, 1.f, 0.f};
				const float from = r.d.hero.pos.y; r.in.loose = true; r.Go(GetRanged(w).raise + GetRanged(w).draw + 0.55f); gone[has ? 1 : 0] = r.d.hero.pos.y - from;
			}
			CHECKM((r.Cues(ReachCue::Step) == 1) == has, "%s steps %d times", Name(w), r.Cues(ReachCue::Step)); (void)n;
		}
		CHECKM(gone[1] > gone[0] + 150.f, "%s: %.0f cm aside without and %.0f with", Name(w), D(gone[0]), D(gone[1]));
	}
	float far_[3] = {};
	int k = 0;
	for (const float fps : {30.f, 60.f, 144.f})
	{
		Range r(Weapon::StreetShortbow, {Ability::VolleyStep}); r.frame = 1.f / fps;
		r.in.move = {-1.f, 0.f, 0.f}; r.in.dodge = true; r.Tick(r.frame); r.in.move = {}; r.Go(0.36f); r.in.aim = r.in.loose = true; r.Go(0.7f);
		const float y = r.d.hero.pos.y; r.in.move = {0.f, -1.f, 0.f}; r.in.loose = false; r.Go(0.4f); far_[k++] = y - r.d.hero.pos.y;
		// The second shot after the same dodge is an ordinary one.
		r.in.loose = true; r.Go(0.6f); r.in.loose = false; r.Go(0.2f); CHECKM(r.Cues(ReachCue::Step) == 1, "%d steps", r.Cues(ReachCue::Step));
	}
	CHECKM(std::fabs(far_[0] - far_[2]) < 30.f && std::fabs(far_[1] - far_[2]) < 30.f, "%.0f, %.0f and %.0f cm", D(far_[0]), D(far_[1]), D(far_[2]));
}

// --- Skyward -----------------------------------------------------------------------------------------------------------------
/** One dive by the book, and an arrow that meets it when it has left the ground. True when the dive was broken off. */
bool Dives(Range& r, int id, const Move& m, float when)
{
	Fighter& f = r.At(id);
	const float flight = Dist2D(f.pos, r.d.hero.pos) / GetRanged(r.d.hero.Current()).speed;
	r.in.aim = r.in.loose = true;
	for (float t = 0.f; t < 1.3f; t += r.frame) { r.Look(r.At(id).pos + Vec3(0.f, 0.f, f.height * 0.5f)); f.act = Act::Free; f.cool = 99.f; r.Tick(r.frame); }
	Fighter& g = r.At(id);
	g.act = Act::Attack; g.t = 0.f; g.hold = m.total; g.mv = &m; g.mvIndex = 0; g.serial = 91000u;
	bool loosed = false;
	for (float t = 0.f; t < m.total - 0.1f; t += r.frame)
	{
		r.Look(r.At(id).pos + Vec3(0.f, 0.f, f.height * 0.5f));
		if (!loosed && t >= m.FirstHit() * when - flight) { loosed = true; r.in.loose = false; }
		r.Tick(r.frame);
		if (r.At(id).act == Act::Reel && r.Cues(ReachCue::Dive) > 0) { return true; }
	}
	return false;
}
void Skies()
{
	const Move& leap = GetFoe(Foe::Hound).moves[0].clip == Clip::Charge ? GetFoe(Foe::Hound).moves[0] : GetFoe(Foe::Hound).moves[1];
	CHECK(leap.clip == Clip::Charge);
	for (const float fps : {30.f, 60.f, 144.f})
	{
		for (const bool has : {false, true})
		{
			Range r = has ? Range(Weapon::StreetShortbow, {Ability::Skyward}) : Range(Weapon::StreetShortbow); r.frame = 1.f / fps;
			const int id = r.Put(Foe::Hound, 520.f); r.At(id).hp = r.At(id).maxHp = 900.f;
			CHECKM(Dives(r, id, leap, 0.85f) == has, "at %.0f, %s the skill", D(fps), has ? "with" : "without");
		}
	}
	{ // Before it has left the ground it is an arrow like any other.
		Range r(Weapon::StreetShortbow, {Ability::Skyward}); const int id = r.Put(Foe::Hound, 520.f); r.At(id).hp = r.At(id).maxHp = 900.f; CHECK(!Dives(r, id, leap, 0.1f)); }
	// Guardians who come down from above. Each goes on fighting afterwards.
	int tried = 0;
	for (int b = 0; b < kBosses; ++b)
	{
		const BossDef& def = GetBoss(static_cast<Boss>(b));
		for (const BossMove& m : def.moves)
		{
			if (m.move.clip != Clip::Plunge) { continue; }
			++tried;
			for (const bool has : {false, true})
			{
				Range r = has ? Range(Weapon::StreetShortbow, {Ability::Skyward}) : Range(Weapon::StreetShortbow);
				const int id = r.d.StartBoss(static_cast<Boss>(b), {700.f, 0.f, 0.f}, 180.f, {0.f, 0.f, 0.f}, 1600.f, false);
				r.d.invincible = true;
				bool broke = false;
				for (const float when : {0.8f, 0.6f, 0.95f}) { if (broke) { break; } Fighter& f = r.At(id); f.hp = f.maxHp = 90000.f; f.guard = f.maxGuard = 9000.f; f.pos = {700.f, 0.f, 0.f}; r.d.hero.pos = {}; r.log.clear(); broke = Dives(r, id, m.move, when); }
				CHECKM(broke == has, "%s, %s %s the skill", def.name, m.move.id, has ? "with" : "without");
				if (!has) { continue; }
				r.in = HeroInput(); r.in.lock = -1;
				int blows = 0;
				for (float t = 0.f; t < 14.f; t += r.frame) { const Act was = r.At(id).act; r.At(id).cool = std::min(r.At(id).cool, 2.f); r.Tick(r.frame); blows += was != Act::Attack && r.At(id).act == Act::Attack ? 1 : 0; }
				CHECKM(blows > 0, "%s does nothing any more after %s", def.name, m.move.id);
			}
		}
	}
	CHECKM(tried >= 5, "%d guardians dive", tried);
}

// --- Bank Shot ---------------------------------------------------------------------------------------------------------------
void Bank()
{
	for (const Weapon w : All())
	{
		const RangedDef& d = GetRanged(w);
		const bool drum = Of(w) == Style::Sling;
		const auto Shot_ = [&](bool has, float settle, float fps, bool hip) {
			Range r = has ? Range(w, {Ability::BankShot}) : Range(w);
			r.frame = 1.f / fps;
			// The plate looks south and a little east. The latch lies where the light would go, in a niche that he cannot see into.
			ReachSpot& p = r.Hang(SpotKind::Plate, {700.f, 0.f, 150.f}, 90.f); p.face = {-1.f, 0.f, 0.f}; p.wide = 92.f; p.tall = 72.f;
			r.Wall({701.f, -92.f, 78.f}, {707.f, 92.f, 222.f});
			r.Hang(SpotKind::Latch, {120.f, 560.f, 118.f}, 24.f);
			r.d.hero.pos = {120.f, -560.f, 0.f};
			if (hip) { r.Look({700.f, 0.f, 150.f}); r.in.loose = true; r.Go(d.raise + 0.1f); r.in.loose = false; r.Go(0.05f); }
			else { r.Shoot({700.f, 0.f, 150.f}, settle); }
			r.Go(1.2f);
			return r.Struck(SpotKind::Latch); };
		CHECKM(Shot_(false, 1.4f, 60.f, false) == 0, "%s opens it without the skill", Name(w));
		for (const float fps : {30.f, 60.f, 144.f}) { CHECKM(Shot_(true, 1.4f, fps, false) == 1, "%s at %.0f does not get to the latch", Name(w), D(fps)); }
		if (Pulls(d.style) && !drum) { CHECKM(Shot_(true, 0.f, 60.f, true) == 0, "%s from the hip turns at the plate", Name(w)); }
	}
	{ // Straight at the latch does nothing, and a man round the corner can be had.
		Range r(Weapon::StreetShortbow, {Ability::BankShot}); r.Hang(SpotKind::Latch, {600.f, 0.f, 118.f}, 24.f); r.Shoot({600.f, 0.f, 118.f}, 0.6f); r.Go(0.5f); CHECK(r.Struck(SpotKind::Latch) == 0);
		for (const bool has : {false, true})
		{
			Range q = has ? Range(Weapon::StreetShortbow, {Ability::BankShot}) : Range(Weapon::StreetShortbow);
			ReachSpot& p = q.Hang(SpotKind::Plate, {700.f, 0.f, 150.f}, 90.f); p.face = {-1.f, 0.f, 0.f}; p.wide = 92.f; p.tall = 72.f;
			q.Wall({701.f, -92.f, 78.f}, {707.f, 92.f, 222.f}); q.Wall({0.f, 20.f, 0.f}, {420.f, 40.f, 300.f});
			q.d.hero.pos = {120.f, -560.f, 0.f};
			const int id = q.Hold(Foe::Watchman, 160.f, 560.f); q.At(id).hp = q.At(id).maxHp = 900.f;
			q.Shoot({700.f, 0.f, 150.f}, 0.8f); q.Go(0.8f);
			CHECKM((q.At(id).hp < 900.f) == has, "%.1f", D(q.At(id).hp)); } }
}

// --- Clear Lane -----------------------------------------------------------------------------------------------------------------
void Lane()
{
	int through = 0, more = 0;
	for (const Weapon w : All())
	{
		if (w == Weapon::LedgerBow) { continue; }
		const auto Line = [&](bool has, bool open, float settle, int* cues) {
			Range r = has ? Range(w, {Ability::ClearLane}) : Range(w);
			const int a = r.Put(Foe::Halberdier, 420.f), b = r.Put(Foe::Halberdier, 620.f), c = r.Put(Foe::Halberdier, 820.f);
			for (const int id : {a, b, c}) { Fighter& f = r.At(id); f.hp = f.maxHp = 5000.f; f.guard = f.maxGuard = 5000.f; if (open) { f.act = Act::GuardBroken; f.hold = 30.f; f.t = 0.f; } }
			if (!r.d.boss.Active()) { r.d.raining = false; }
			r.Shoot({420.f, 0.f, 120.f}, settle); r.Go(0.35f);
			int n = 0; for (const int id : {a, b, c}) { n += r.At(id).hp < 4999.f ? 1 : 0; }
			if (cues) { *cues = r.Cues(ReachCue::Lane); }
			return n; };
		const RangedDef& d = GetRanged(w);
		int cues = 0;
		const int off = Line(false, true, 1.0f, nullptr), on = Line(true, true, 1.0f, &cues), shut = Line(true, false, 1.0f, nullptr), shutOff = Line(false, false, 1.0f, nullptr);
		if (d.pierce > 0) { ++more; CHECKM(on >= off, "%s: %d and %d", Name(w), off, on); continue; }
		if (off == 1) { ++through; CHECKM(on == 2 && cues == 1, "%s goes through %d without and %d with", Name(w), off, on); }
		CHECKM(shut == shutOff, "%s goes through somebody who stands guarded: %d and %d", Name(w), shutOff, shut);
	}
	std::printf("  Clear Lane: %d weapons go through one more, %d go through people anyway\n", through, more);
	CHECKM(through >= 30, "%d", through);
	{ // Half a pull does not.
		Range r(Weapon::StreetShortbow, {Ability::ClearLane}); const int a = r.Put(Foe::Halberdier, 420.f), b = r.Put(Foe::Halberdier, 620.f);
		for (const int id : {a, b}) { Fighter& f = r.At(id); f.hp = f.maxHp = 900.f; f.act = Act::GuardBroken; f.hold = 30.f; }
		r.Look({420.f, 0.f, 120.f}); r.in.aim = r.in.loose = true; r.Go(r.Def().raise + r.Def().draw * 0.6f); r.in.loose = false; r.Go(0.5f);
		CHECK(r.At(a).hp < 900.f && r.At(b).hp >= 900.f); }
}

// --- The same at 30, 60 and 144 pictures, for what has not been counted that way above ------------------------------------------------
void Frames()
{
	for (const Weapon w : {Weapon::StreetShortbow, Weapon::CourierKnives, Weapon::WatchCrossbow})
	{
		for (const float fps : {30.f, 60.f, 144.f})
		{
			for (const bool has : {false, true})
			{
				{ Range r = has ? Range(w, {Ability::Pinpoint}) : Range(w); r.frame = 1.f / fps; const int id = r.Hold(Foe::Bulwark, 600.f); r.At(id).hp = r.At(id).maxHp = 5000.f; r.Shoot(BuckleOf(r.At(id)), 0.6f); r.Go(0.5f); CHECKM((r.Cues(ReachCue::Buckle) == 1) == has, "%s on the buckle at %.0f", Name(w), D(fps)); }
				{ Range r = has ? Range(w, {Ability::BellRinger}) : Range(w); r.frame = 1.f / fps; r.Hang(SpotKind::Bell, {1100.f, 0.f, 260.f}, 70.f); r.Shoot({1100.f, 0.f, 260.f}, 0.5f); r.Go(0.8f); CHECKM((r.Struck(SpotKind::Bell) == 1) == has, "%s on the bell at %.0f", Name(w), D(fps)); }
				{ Range r = has ? Range(w, {Ability::CutCord}) : Range(w); r.frame = 1.f / fps; r.Hang(SpotKind::Tie, {900.f, 0.f, 430.f}, 24.f); r.Shoot({900.f, 0.f, 430.f}, 1.f); r.Go(0.8f); CHECKM((r.Struck(SpotKind::Tie) == 1) == has, "%s on the tie at %.0f", Name(w), D(fps)); }
				{ Range r = has ? Range(w, {Ability::ClearLane}) : Range(w); r.frame = 1.f / fps; int ids[2]; for (int i = 0; i < 2; ++i) { ids[i] = r.Put(Foe::Halberdier, 420.f + 200.f * static_cast<float>(i)); Fighter& f = r.At(ids[i]); f.hp = f.maxHp = 5000.f; f.act = Act::GuardBroken; f.hold = 30.f; f.t = 0.f; } r.Shoot({420.f, 0.f, 120.f}, 1.f); r.Go(0.4f); if (GetRanged(w).pierce == 0) { CHECKM(r.At(ids[0]).hp < 4999.f && (r.At(ids[1]).hp < 4999.f) == has, "%s through one at %.0f", Name(w), D(fps)); } }
			}
		}
	}
}

// --- From the saddle, and with an element on the point ------------------------------------------------------------------------------
void Together()
{
	// In the saddle he steadies his aim, hits a buckle, a bell, a tie and a plate as on foot. He steps aside only on his own feet.
	const std::initializer_list<Ability> all = {Ability::SightLine, Ability::Pinpoint, Ability::ShallowArc, Ability::ReturnFlight, Ability::BellRinger, Ability::CutCord, Ability::VolleyStep, Ability::Skyward, Ability::BankShot, Ability::ClearLane};
	int rides = 0;
	for (const Weapon w : All())
	{
		const float far_ = std::min(GetRanged(w).reach * 0.5f, 800.f);
		Range r(w, all); r.in.mounted = true; r.in.pace = 500.f;
		r.Hang(SpotKind::Tie, {far_, 0.f, 430.f}, 24.f); r.Shoot({far_, 0.f, 430.f}, 1.6f); r.Go(0.8f);
		if (GetRanged(w).mounted) { ++rides; }
		CHECKM(!GetRanged(w).mounted || (r.Struck(SpotKind::Tie) == 1 && r.Cues(ReachCue::Step) == 0 && r.Cues(ReachCue::Lined) >= 1), "%s from the saddle: %d", Name(w), r.Struck(SpotKind::Tie));
		// An element on the point, and every skill at once: the buckle opens once, and the element goes off once.
		const auto Lit = [&](bool has) {
			Range q = has ? Range(w, all) : Range(w); q.Charge(Element::Fire, 30.f);
			const int id = q.Hold(Foe::Bulwark, std::min(600.f, GetRanged(w).reach * 0.6f)); Fighter& f = q.At(id); f.hp = f.maxHp = 5000.f; f.guard = f.maxGuard = 5000.f;
			q.Shoot(BuckleOf(f), 0.9f); q.Go(0.5f);
			int lit = 0; for (const Event& e : q.log) { lit += e.type == Ev::Burst ? 1 : 0; }
			return std::array<int, 3>{lit, q.Cues(ReachCue::Buckle), q.At(id).burn > 0.f ? 1 : 0}; };
		const std::array<int, 3> off = Lit(false), on = Lit(true);
		if (w == Weapon::LedgerBow) { continue; }
		CHECKM(on[0] == off[0] && on[1] == 1 && off[1] == 0 && on[2] == off[2], "%s with fire: %d and %d bursts, %d buckles", Name(w), off[0], on[0], on[1]);
	}
	CHECKM(rides >= 10, "%d weapons for the saddle", rides);
	{ // A bell struck with fire on the arrow: the fire stays at the bell.
		Range r(Weapon::StreetShortbow, {Ability::BellRinger}); r.Charge(Element::Fire, 30.f); r.Hang(SpotKind::Bell, {900.f, 0.f, 260.f}, 70.f); r.Shoot({900.f, 0.f, 260.f}, 0.3f); r.Go(0.6f);
		int lit = 0; for (const Event& e : r.log) { lit += e.type == Ev::Burst ? 1 : 0; } CHECKM(lit == 1 && r.d.lodged.size() == 1, "%d bursts and %zu arrows to pick up", lit, r.d.lodged.size()); }
}

// --- The three stats, each felt once ----------------------------------------------------------------------------------------------
void Stats()
{
	for (const Weapon w : All())
	{
		const auto Speed = [&](bool has) { Range r(w, {}, has ? Stat::ShotSpeed : Stat::Count); r.in.aim = true; r.Shoot({900.f, 0.f, 140.f}, 0.1f); for (int i = 0; i < 20 && !r.Flying(); ++i) { r.Tick(); } const Shot* s = r.Flying(); return s && !s->home ? Len(s->vel) : -1.f; };
		const Case book({}, Stat::ShotSpeed), steady({}, Stat::AimSteady), posture({}, Stat::RangedPosture);
		const float v0 = Speed(false), v1 = Speed(true), want = book.book.Mul(Stat::ShotSpeed);
		CHECKM(v0 > 0.f && v1 > 0.f && std::fabs(v1 / v0 / want - 1.f) < 0.05f && want > 1.04f, "%s flies at %.0f and %.0f, promised x%.2f", Name(w), D(v0), D(v1), D(want));
		const auto Spread = [&](bool has) { Range r(w, {}, has ? Stat::AimSteady : Stat::Count); r.in.aim = true; r.in.loose = false; r.Look({2000.f, 0.f, 140.f}); r.in.move = {0.f, 0.5f, 0.f}; r.Go(GetRanged(w).raise + 0.5f); return r.d.hero.aim.spread; };     // before Sight Line, which lies on the way, has its say
		const float s0 = Spread(false), s1 = Spread(true), less = steady.book.Mul(Stat::AimSteady);
		CHECKM(s0 > 0.f && std::fabs(s0 / s1 / less - 1.f) < 0.03f, "%s strays %.2f and %.2f degrees, promised 1/%.2f", Name(w), D(s0), D(s1), D(less));
		const auto Posture = [&](bool has) { Range r(w, {}, has ? Stat::RangedPosture : Stat::Count); const int id = r.Put(Foe::Dummy, 500.f); r.At(id).guard = r.At(id).maxGuard = 9000.f; r.At(id).hp = r.At(id).maxHp = 9000.f; r.Shoot({500.f, 0.f, 120.f}, 0.1f); r.Go(0.10f); return 9000.f - r.At(id).guard; };
		if (w == Weapon::LedgerBow) { continue; }
		const float g0 = Posture(false), g1 = Posture(true), more = posture.book.Mul(Stat::RangedPosture);
		CHECKM(g0 > 0.f && g1 / g0 > 1.f + (more - 1.f) * 0.5f && g1 / g0 < more * 1.04f, "%s takes %.1f and %.1f guard, promised x%.2f", Name(w), D(g0), D(g1), D(more));
	}
}
} // namespace

int main()
{
	Table(); Sight(); Pins(); Over(); Back(); Hung(); Steps(); Skies(); Bank(); Lane(); Frames(); Together(); Stats();
	return Done("reach");
}
