// The ten skills of Rider, with and without, in the saddle and with the keys a player has.
#include "cases.h"
#include "ab/Horse.h"
#include "ab/Cast.h"
using namespace ab;

/** One horse on a flat field, moved the way the host moves her. Walls stand in the way when a case puts them there. */
struct Field
{
	explicit Field(std::initializer_list<Ability> have = {}) : c(have) { s.Bind(&c.book, &c.world); s.Reset({}, 0.f); s.Saddle({}, 0.f, 1080.f, 1950.f, 1.f, 730.f); in.move = {1.f, 0.f, 0.f}; in.loose = true; }
	void Tick()
	{
		s.Tick(dt, in);
		in.jump = in.drop = false;
		s.pos += s.vel * dt;
		if (s.pos.z <= 0.f && s.vel.z <= 0.f) { s.pos.z = 0.f; if (!s.grounded) { s.grounded = true; } }
		top = std::max(top, s.Pace()); t += dt;
	}
	void Run(float seconds) { for (float k = 0.f; k < seconds; k += dt) { Tick(); } }
	int Did(Step e) const { int n = 0; for (const StepEvent& x : s.events) { n += x.type == e ? 1 : 0; } return n; }
	Case c;
	Stride s;
	StrideInput in;
	float top = 0.f, t = 0.f, dt = 1.f / 60.f;
};
template <class R> static std::pair<R, R> Two(Ability a, const std::function<R(Field&)>& scene) { Field off, on({a}); CHECK(!off.c.book.Has(a) && on.c.book.Has(a)); const R x = scene(off), y = scene(on); return {x, y}; }
static double D(float v) { return static_cast<double>(v); }

static void Gaits()
{
	{ // Soft Hand: seconds from letting go of the gallop until she faces the side road, and how far she drifted past it.
		struct Bend { float t, past; };
		const auto bend = [](Field& f) { f.in.sprint = true; f.Run(3.f); const float from = f.s.pos.x; f.in.sprint = false; f.Tick(); f.in.move = {0.f, 1.f, 0.f}; float t = 0.f; while (std::fabs(Wrap180(90.f - f.s.yaw)) > 8.f && t < 4.f) { f.Tick(); t += 1.f / 60.f; } return Bend{t, f.s.pos.x - from}; };
		const auto r = Two<Bend>(Ability::SoftHand, bend); std::printf("  Soft Hand: a right angle in %.2f s and %.0f cm against %.2f s and %.0f cm\n", D(r.second.t), D(r.second.past), D(r.first.t), D(r.first.past));
		CHECKM(r.first.t > 0.5f && r.second.t < r.first.t * 0.85f && r.second.past < r.first.past * 0.85f, "no tighter turn");
		// On paving it does nothing, and nothing without letting go.
		const auto p = Two<Bend>(Ability::SoftHand, [&](Field& f) { f.in.loose = false; return bend(f); }); CHECK(std::fabs(p.first.t - p.second.t) < 0.001f);
		const auto k = Two<float>(Ability::SoftHand, [](Field& f) { f.in.sprint = true; f.Run(3.f); f.in.move = {0.f, 1.f, 0.f}; f.Run(0.5f); return f.s.yaw; }); CHECK(std::fabs(k.first - k.second) < 0.001f); }
	{ // Heel Turn: from a stop under the brake to full about, moving off.
		const auto about = [](Field& f) { f.Run(2.f); f.in.move = {}; f.in.dropHeld = f.in.drop = true; for (int i = 0; i < 240 && f.s.Pace() >= 60.f; ++i) { f.Tick(); } CHECK(f.s.Pace() < 90.f); f.in.dropHeld = false; f.in.move = {-1.f, 0.f, 0.f}; float t = 0.f; while ((f.s.Pace() < 450.f || std::fabs(Wrap180(180.f - f.s.yaw)) > 30.f) && t < 5.f) { f.Tick(); t += f.dt; } return t; };
		const auto r = Two<float>(Ability::HeelTurn, about); std::printf("  Heel Turn: about and off in %.2f s against %.2f s\n", D(r.second), D(r.first)); CHECKM(r.second < r.first * 0.55f && r.second < 0.75f, "no sharper turn");
		for (const float rate : {30.f, 50.f, 144.f}) { const auto x = Two<float>(Ability::HeelTurn, [&](Field& f) { f.dt = 1.f / rate; return about(f); }); CHECKM(x.second < x.first * 0.55f && x.second < 0.75f, "%.2f s against %.2f s at %.0f frames per second", D(x.second), D(x.first), D(rate)); }
		// Between two walls there is no room for it.
		const auto n = Two<float>(Ability::HeelTurn, [&](Field& f) { for (int i = 0; i < 40; ++i) { f.c.world.walls.push_back({{static_cast<float>(i) * 100.f, 170.f, 0.f}, 40.f}); f.c.world.walls.push_back({{static_cast<float>(i) * 100.f, -170.f, 0.f}, 40.f}); } return about(f); }); CHECKM(std::fabs(n.first - n.second) < 0.02f, "in an alley %.2f and %.2f", D(n.first), D(n.second)); }
	{ // Spur: over a jump, down, and the key tapped once.
		const auto leap = [](Field& f, float wait) { f.in.sprint = true; f.Run(4.f); f.top = 0.f; f.in.jump = true; f.Tick(); CHECK(!f.s.grounded); f.in.sprint = false; for (int i = 0; i < 200 && !f.s.grounded; ++i) { f.Tick(); } f.in.sprint = false; f.Run(wait); f.in.sprint = true; f.Tick(); f.in.sprint = false; const Vec3 from = f.s.pos; f.top = 0.f; f.Run(1.2f); return Dist2D(from, f.s.pos); };
		const auto r = Two<float>(Ability::Spur, [&](Field& f) { const float d = leap(f, 0.15f); CHECKM(f.c.book.Has(Ability::Spur) == (f.top > 2200.f), "top speed %.0f", D(f.top)); return d; }); std::printf("  Spur: %.0f cm in the 1.2 s after a tap against %.0f\n", D(r.second), D(r.first)); CHECKM(r.second > r.first * 1.25f, "no burst");
		const auto l = Two<float>(Ability::Spur, [&](Field& f) { return leap(f, 0.9f); }); CHECKM(std::fabs(l.first - l.second) < 1.f, "a tap that comes late should do nothing");
		Field f({Ability::Spur}); leap(f, 0.1f); f.Run(2.f); CHECKM(f.s.Pace() < 1150.f, "the burst should be short, she still runs %.0f", D(f.s.Pace())); }
}

static void Blows()
{
	const auto hit = [](Case& c, const Vec3& from, int flags, float yaw) { const int id = c.Put(Foe::Bulwark, from.x, from.y); c.in.mounted = true; c.in.saddle = yaw; c.in.pace = 600.f; const float hp = c.d.hero.hp; c.Strikes(id, flags, 0.2f, 20.f, 15.f); c.Run(0.4f); return hp - c.d.hero.hp; };
	{ // Saddle Guard: from the flank, no key held.
		const auto r = Both<float>(Ability::SaddleGuard, [&](Case& c) { return hit(c, {0.f, 180.f, 0.f}, SF_None, 0.f); }); CHECKM(r.first > 5.f && r.second <= 0.f, "Saddle Guard: loses %.0f against %.0f", D(r.second), D(r.first));
		Case a({Ability::SaddleGuard}); CHECKM(hit(a, {180.f, 0.f, 0.f}, SF_None, 0.f) > 5.f, "a blow from ahead is no glancing blow");
		Case b({Ability::SaddleGuard}); CHECKM(hit(b, {0.f, 180.f, 0.f}, SF_Heavy, 0.f) > 5.f, "a heavy blow goes through");
		Case t({Ability::SaddleGuard}); CHECK(hit(t, {0.f, 180.f, 0.f}, SF_None, 0.f) <= 0.f); const float hp = t.d.hero.hp; t.Strikes(t.d.foes[0].id, SF_None, 0.2f, 20.f, 15.f); t.d.hero.invuln = 0.f; t.Run(0.4f); CHECKM(t.d.hero.hp < hp, "the second blow at once should land");
		Case w({Ability::SaddleGuard}); const int id = w.Put(Foe::Bulwark, 0.f, 180.f); const float full = w.d.hero.hp; w.Strikes(id, SF_None, 0.2f, 20.f, 15.f); w.Run(0.4f); CHECKM(w.d.hero.hp < full, "on foot it is of no use"); }
	{ // Stirrup Cut: the same cut at a raised shield, on the beat and off it.
		struct Cut { float hp, guard; bool blocked; };
		const auto cut = [](Case& c, bool beat) { const int id = c.Put(Foe::Bulwark, 190.f, 60.f); c.At(id).cool = 99.f; c.in.lock = id; c.in.mounted = true; c.in.pace = 900.f; c.Run(0.3f); const float hp = c.At(id).hp, g = c.At(id).guard; c.in.light = true; c.in.beat = beat; c.Tick(); c.in.beat = false; c.Run(0.5f); return Cut{hp - c.At(id).hp, g - c.At(id).guard, c.seen[Ev::Block] > 0}; };
		const auto r = Both<Cut>(Ability::StirrupCut, [&](Case& c) { return cut(c, true); }); std::printf("  Stirrup Cut: %.1f damage and %.1f guard against %.1f and %.1f\n", D(r.second.hp), D(r.second.guard), D(r.first.hp), D(r.first.guard)); CHECKM(r.second.hp > r.first.hp * 1.5f && r.second.guard > r.first.guard, "the shield still stands in the way");
		const auto o = Both<Cut>(Ability::StirrupCut, [&](Case& c) { return cut(c, false); }); CHECKM(std::fabs(o.first.hp - o.second.hp) < 0.6f, "off the beat %.1f and %.1f", D(o.first.hp), D(o.second.hp)); }
	{ // The beat itself: what the rules count is what the skeleton shows.
		Field f; HorseRig h; h.Reset(Mount::Sable); f.Run(2.f);
		float worst = 0.f; int landed = 0, near_ = 0, frames = 0;
		for (int i = 0; i < 600; ++i)
		{
			f.in.sprint = i > 200; if (i == 400) { f.in.jump = true; }
			f.Tick();
			HorseInput hi; hi.pos = f.s.pos; hi.yaw = f.s.yaw; hi.pace = f.s.Pace(); hi.turn = f.s.Turning(); hi.grounded = f.s.grounded; hi.rise = f.s.vel.z; hi.ridden = true; hi.beat = f.s.HoofBeat();
			h.Tick(1.f / 60.f, hi);
			if (f.s.HoofBeat() < 0.f) { continue; }
			++frames; near_ += f.s.OffBeat() < Game::kOnBeat ? 1 : 0;
			for (const HorseRig::Fall& k : h.falls) { if (k.foot == 0) { ++landed; worst = std::max(worst, f.s.OffBeat()); } }
		}
		std::printf("  %d falls of the lead hoof, at most %.3f s off the beat, which is on for %.0f%% of a ride\n", landed, D(worst), 100. * near_ / frames);
		CHECK(landed > 15 && worst < 0.03f && near_ > frames / 6 && near_ < frames / 2); }
}

static void Settle(Rig& r) { for (int i = 0; i < 40; ++i) { r.Tick(); } }
static bool Up(Rig& r)
{
	Pad p; p.mount = true;
	for (int k = 0; k < 4 && !r.g.Riding(); ++k) { r.Tick(p); for (int i = 0; i < 200 && r.g.steed.state == Ride::Coming; ++i) { r.Tick(); } for (int i = 0; i < 400 && !r.g.steed.Near(r.g.stride.pos); ++i) { Pad w; w.move = Norm(Flat(r.g.steed.pos - r.g.stride.pos)); r.Tick(w); } r.Tick(p); Settle(r); }
	return r.g.Riding() && r.g.stride.Riding();
}
/** Puts horse and rider at a place, facing a way, already at a pace. */
static void Seat(Rig& r, const Vec3& at, float yaw, float pace)
{
	const MountDef& m = GetMount(Mount::Sable);
	r.g.stride.Saddle(at, yaw, m.canter, m.gallop, m.turn, m.jump, YawDir(yaw) * pace);
	r.g.steed.state = Ride::Ridden; r.g.steed.pos = at; r.g.steed.yaw = yaw; r.g.lens.yaw = yaw; r.g.duel.hero.pos = at;
}
/** The straightest and longest leg of any road, away from every town. */
static void Straight(const World& w, Vec3& a, Vec3& b)
{
	float longest = 0.f;
	for (const std::vector<Vec3>& way : w.roads) { for (size_t i = 0; i + 1 < way.size(); ++i) { const float d = Dist2D(way[i], way[i + 1]); if (d > longest) { longest = d; a = way[i]; b = way[i + 1]; } } }
	a = OnLand(a.x / kM, a.y / kM); b = OnLand(b.x / kM, b.y / kM);
}

static void Outside()
{
	{ // Low Branch: straight at the awning of a stall on the bell road. Under it with the skill, a stop or a detour without.
		struct Pass { bool under, seated; float high; };
		const auto run = [](bool have)
		{
			Rig r; Begin(r); if (have) { Give(r, Ability::LowBranch); }
			const Vec3 awning(340.f, -7620.f, 1600.f);
			Vec3 from = awning - Vec3(0.f, 680.f, 0.f);
			from.z = r.world.Ground(from + Vec3(0.f, 0.f, 200.f), 600.f);
			Seat(r, from, 90.f, 800.f);
			Pass out{false, false, 0.f};
			for (int i = 0; i < 260; ++i)
			{
				Pad p; p.move = {0.f, 1.f, 0.f}; p.slideHeld = r.g.stride.pos.y > awning.y - 700.f && r.g.stride.pos.y < awning.y + 300.f; p.slide = i == 0;
				r.Tick(p);
				const bool in_ = std::fabs(r.g.stride.pos.y - awning.y) < 120.f && std::fabs(r.g.stride.pos.x - awning.x) < 90.f;
				if (in_) { out.under = true; out.high = r.g.stride.height; CHECK(r.world.Free(r.g.stride.pos + Vec3(0.f, 0.f, 20.f), 34.f, r.g.stride.height - 30.f)); }
				if (r.g.stride.pos.y > awning.y + 900.f) { break; }
			}
			out.seated = r.g.Riding() && r.g.stride.pos.y > awning.y + 250.f && r.g.stride.height > 220.f;
			return out;
		};
		const Pass a = run(false), b = run(true);
		CHECKM(!a.under && b.under && b.seated && b.high < 200.f, "Low Branch: without %d, with %d, seated again %d, %.0f cm high", a.under, b.under, b.seated, D(b.high)); }
	{ // Running Start: a press while running beside her, and the pace a moment later.
		const auto run = [](bool have, float share)
		{
			Rig r; Begin(r); if (have) { Give(r, Ability::RunningStart); }
			Vec3 a, b; Straight(r.world, a, b); const Vec3 dir = Norm(Flat(b - a));
			const Vec3 at = Mix(a, b, 0.3f);
			r.Teleport(OnLand(at.x / kM, at.y / kM), DirYaw(dir)); Settle(r); r.Clear(30.f);
			Vec3 horse = r.g.stride.pos + dir * 700.f; horse.z = r.world.Ground(horse + Vec3(0.f, 0.f, 200.f), 600.f);
			r.g.steed.who = Mount::Sable; r.g.steed.Wait(horse, DirYaw(dir) + 90.f);
			Pad p; p.move = dir * share; p.sprint = share > 0.9f;
			for (int i = 0; i < 300 && !r.g.steed.Near(r.g.stride.pos); ++i) { r.Tick(p); }
			p.mount = true; r.Tick(p); p.mount = false;
			CHECK(r.g.Riding());
			float slow = 1e9f;
			for (int i = 0; i < 30; ++i) { r.Tick(p); if (!r.g.duel.hero.warping) { slow = std::min(slow, r.g.stride.Pace()); } }
			CHECK(std::fabs(Wrap180(DirYaw(dir) - r.g.stride.yaw)) < (have && share > 0.5f ? 25.f : 180.f));
			return slow;
		};
		const float a = run(false, 1.f), b = run(true, 1.f), w = run(true, 0.3f);
		std::printf("  Running Start: slowest pace after mounting %.0f against %.0f, from a walk %.0f\n", D(b), D(a), D(w));
		CHECKM(a < 250.f && b > 900.f && w < 250.f, "no running start"); }
	{ // A save loaded while she still swings into the saddle, burning, with an element on the blade: she stands where the save says, and nothing of the old game clings to her.
		Rig r; Begin(r); Give(r, Ability::RunningStart);
		Vec3 a, b; Straight(r.world, a, b); const Vec3 dir = Norm(Flat(b - a)), at = Mix(a, b, 0.3f);
		r.g.prog.introSeen = true; const std::string save = r.g.SaveText(); const float faces = r.g.prog.safeYaw;
		r.Teleport(OnLand(at.x / kM, at.y / kM), DirYaw(dir)); Settle(r); r.Clear(30.f);
		Vec3 horse = r.g.stride.pos + dir * 700.f; horse.z = r.world.Ground(horse + Vec3(0.f, 0.f, 200.f), 600.f);
		r.g.steed.who = Mount::Sable; r.g.steed.Wait(horse, DirYaw(dir) + 90.f);
		Pad p; p.move = dir; p.sprint = true;
		for (int i = 0; i < 300 && !r.g.steed.Near(r.g.stride.pos); ++i) { r.Tick(p); }
		p.mount = true; r.Tick(p); r.Tick(); CHECK(r.g.Riding() && r.g.duel.hero.warping);
		Hero& h = r.g.duel.hero; h.burn = 3.f; h.infuse = 6.f; h.charges = 2; h.awake = 8.f; h.awakeWeapon = h.Current();
		std::string err; CHECK(r.g.LoadGame(save, "", err)); r.walk.s = r.g.stride;
		CHECKM(h.burn <= 0.f && h.infuse <= 0.f && h.charges == 0 && h.awake <= 0.f, "burning %.1f, element %.1f, %d charges, awake %.1f", D(h.burn), D(h.infuse), h.charges, D(h.awake));
		for (int i = 0; i < 30; ++i) { r.Tick(); CHECKM(Dist2D(r.g.stride.pos, r.g.prog.safe) < 200.f, "she is %.0f m from the save point", D(Dist2D(r.g.stride.pos, r.g.prog.safe)) / 100.0); }
		CHECKM(std::fabs(Wrap180(faces - DirYaw(dir))) > 20.f && std::fabs(Wrap180(r.g.stride.yaw - faces)) < 2.f, "she faces %.0f and the save says %.0f", D(r.g.stride.yaw), D(faces)); }
	{ // Rein Check: down the last road to the fallen bridge, brake, and see which way and how fast she goes.
		const auto run = [](bool have, bool& road)
		{
			Rig r; Begin(r); if (have) { Give(r, Ability::ReinCheck); }
			// The bridge head of the court road. The spans beyond it are not raised yet.
			const Vec3 at(106600.f, 89300.f, r.world.Ground({106600.f, 89300.f, 30500.f}, 1500.f)); const float yaw = 180.f;
			CHECKM(r.world.Ground(at + YawDir(yaw) * 3500.f + Vec3(0.f, 0.f, 200.f), 1500.f) < -1e8f, "the bridge should be missing");
			Seat(r, at, yaw, 1000.f); Pad p; p.move = YawDir(yaw); r.Tick(p);
			while (r.g.stride.pos.x > 105650.f) { r.Tick(p); }
			p.slide = p.slideHeld = true; r.Tick(p); p.slide = p.slideHeld = false;
			float slow = 1e9f;
			for (int i = 0; i < 130; ++i) { p.slideHeld = i < 25; p.move = YawDir(r.g.lens.yaw); r.Tick(p); slow = std::min(slow, r.g.stride.Pace()); }
			CHECKM(r.g.Riding() && r.g.stride.pos.z > at.z - 700.f, "she went over the edge");
			road = false;
			for (const std::vector<Vec3>& way : r.world.roads) { for (size_t i = 0; i + 1 < way.size(); ++i) { const Vec3 d = Flat(way[i + 1] - way[i]); const float t = Clamp01(Dot(Flat(r.g.stride.pos - way[i]), d) / std::max(Dot(d, d), 1.f)), off = Dist2D(way[i] + d * t, r.g.stride.pos), turn = std::fabs(Wrap180(DirYaw(d) - r.g.stride.yaw)); road = road || (off < 900.f && (turn < 35.f || turn > 145.f)); } }
			std::printf("  Rein Check at %.0f, %.0f: slowest %.0f, turned %.0f degrees\n", D(at.x / kM), D(at.y / kM), D(slow), D(std::fabs(Wrap180(r.g.stride.yaw - yaw))));
			return std::pair<float, float>(slow, std::fabs(Wrap180(r.g.stride.yaw - yaw)));
		};
		bool ra = false, rb = false;
		const auto a = run(false, ra), b = run(true, rb);
		CHECKM(a.first < 250.f && b.first > 350.f && b.second > 40.f && rb, "no way round was found"); }
	{ // Flying Exit: a foe 12 m off, and the same leap at full gallop.
		struct Leap { bool went; float harm; };
		const auto run = [](bool have, float far_, float pace)
		{
			Rig r; Begin(r); if (have) { Give(r, Ability::FlyingExit); }
			Vec3 a, b; Straight(r.world, a, b); const Vec3 dir = Norm(Flat(b - a)), at = Mix(a, b, 0.3f);
			r.Teleport(OnLand(at.x / kM, at.y / kM), DirYaw(dir)); Settle(r); r.Clear(30.f);
			Seat(r, r.g.stride.pos, DirYaw(dir), pace);
			Vec3 foe = r.g.stride.pos + dir * far_; foe.z = r.world.Ground(foe + Vec3(0.f, 0.f, 300.f), 900.f);
			const int id = r.d.AddFoe(Foe::Dummy, foe, DirYaw(dir * -1.f), 1); Fighter* f = r.d.Find(id); f->hp = f->maxHp = 2000.f;
			Pad p; p.takedown = true; p.move = dir; r.Tick(p); p.takedown = false;
			const bool went = !r.g.Riding();
			for (int i = 0; i < 70; ++i) { r.Tick(); }
			return Leap{went, 2000.f - r.d.Find(id)->hp};
		};
		const Leap a = run(false, 1250.f, 900.f), b = run(true, 1250.f, 900.f), c = run(false, 700.f, 1850.f), d = run(true, 700.f, 1850.f);
		CHECKM(!a.went && b.went && b.harm > 0.f, "Flying Exit over 12.5 m: %d and %d, %.0f harm", a.went, b.went, D(b.harm));
		CHECKM(c.went && d.went && d.harm > c.harm * 1.3f, "at a gallop it does %.0f against %.0f", D(d.harm), D(c.harm)); }
	{ // Homeward: a rolling dismount, a whistle, and she is at the next shrine when Ren gets there, also after a load.
		const auto run = [](bool have, std::string& save)
		{
			Rig r; Begin(r); if (have) { Give(r, Ability::Homeward); }
			for (const char* id : {"shrine-crownreach", "shrine-cedar"}) { r.g.prog.shrines.insert(id); }
			Vec3 a, b; Straight(r.world, a, b); const Vec3 dir = Norm(Flat(b - a)), at = Mix(a, b, 0.3f);
			r.Teleport(OnLand(at.x / kM, at.y / kM), DirYaw(dir)); Settle(r); r.Clear(30.f);
			Seat(r, r.g.stride.pos, DirYaw(dir), 1000.f);
			Pad p; p.move = dir; for (int i = 0; i < 30; ++i) { r.Tick(p); }
			p.mount = true; r.Tick(p); p = Pad(); r.Run(0.8f);
			CHECK(!r.g.Riding());
			p.mount = true; r.Tick(p);
			// Without the skill a whistle beside her, or away from her, brings her to hand.
			r.Run(3.2f);
			save = r.g.SaveText();
			return r.g.prog.post;
		};
		std::string s0, s1;
		const std::string a = run(false, s0), b = run(true, s1);
		CHECKM(a.empty() && !b.empty(), "Homeward sends her to '%s' against '%s'", b.c_str(), a.c_str());
		Rig r; Begin(r); std::string err; CHECK(r.g.LoadGame(s1, "", err)); CHECKM(r.g.prog.post == b, "the save forgot where she waits: %s", err.c_str()); CHECK(!r.g.steed.Out());
		Vec3 post; CHECK(r.g.PostAt(post));
		r.Teleport(post + Vec3(300.f, 0.f, 0.f)); r.Run(0.5f);
		CHECKM(r.g.steed.state == Ride::Waiting && Dist2D(r.g.steed.pos, post) < 1500.f, "she is not at her post, state %d", static_cast<int>(r.g.steed.state));
		CHECK(Up(r)); CHECK(r.g.prog.post.empty()); }
}

int main() { Gaits(); Blows(); Outside(); return Done("rider"); }
