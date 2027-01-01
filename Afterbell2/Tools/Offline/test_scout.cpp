// The ten skills of Scout, with and without, through the same Pad a player uses. The meadow lies far from every patrol.
#include "cases.h"
#include "ab/Screens.h"
#include "ab/Sound.h"
#include "type.h"
using namespace ab;

static double D(float v) { return static_cast<double>(v); }

/** A quiet meadow in the south-west with a few things put on it: reeds, a wall, a block five metres high and one of three. */
struct Meadow : Rig
{
	static constexpr float X = -480.f, Y = 26.f;
	static Vec3 P(float x, float y) { return OnLand(X + x, Y + y); }
	Meadow()
	{
		std::erase_if(world.items, [](const Placement& p) { return Dist2D(p.pos, P(0.f, 0.f)) < 5500.f; });
		for (const float y : {-3.f, -1.5f, 0.f, 1.5f, 3.f}) { world.Put(Piece::Reeds, X, Y + y); }
		world.Put(Piece::Reeds, X - 4.5f, Y + 1.f);
		world.Put(Piece::Wall, X, Y + 12.f, 90.f);
		world.Put(Piece::Terrace, X - 14.f, Y, 0.f, 5.f, {0.4f, 0.4f, 1.f});
		world.Put(Piece::Terrace, X, Y - 16.f, 0.f, 3.f, {0.4f, 0.4f, 1.f});
		world.BuildSolids();
		std::string err;
		CHECK(g.Setup(&world, &world, SkillText(), err));
	}
	void Fresh(const Vec3& at, float yaw, Ability a, bool with)
	{
		Begin(*this);
		if (with) { Give(*this, a); }
		CHECK(g.book.Has(a) == with);
		d.foes.clear(); g.duel.noises.clear();
		Teleport(at, yaw);
		walk.s = g.stride;
		g.lens.Snap(at, yaw);
		said.clear(); steps = 0;
	}
	int Guard(const Vec3& at, float faces, Foe kind = Foe::Watchman, int band = 7000, std::vector<Vec3> beat = {})
	{
		const int id = d.AddFoe(kind, at, faces, band);
		Fighter& f = *d.Find(id);
		f.aware = false; f.home = at; f.faces = faces; f.beat = beat.empty() ? std::vector<Vec3>{at} : std::move(beat);
		return id;
	}
	Fighter& F(int id) { return *d.Find(id); }
	void Step(const Pad& p = {}) { Tick(p); for (const Event& e : g.events) { if (e.type == Ev::Footstep) { ++steps; heard = e.tag; } } g.events.clear(); }
	void Wait(float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { Step(); } }
	void Crouch() { for (int i = 0; i < 30 && !g.stride.crouched; ++i) { Pad p; p.slide = i % 10 == 0; Step(p); } CHECK(g.stride.crouched); }
	/** Walks straight at a point and stops there. */
	bool To(const Vec3& at, float most, float near_ = 25.f) { for (float t = 0.f; t < most; t += 1.f / 60.f) { if (Dist2D(at, g.stride.pos) < near_) { return true; } Pad p; p.move = Norm(Flat(at - g.stride.pos)); Step(p); } return false; }
	/** Somewhere else at once, while everybody stays where he is. */
	void Shift(const Vec3& at, float yaw = 0.f) { g.stride.Reset(at, yaw); walk.s = g.stride; g.lens.Snap(at, yaw); d.hero.pos = at; }
	bool Said(const char* a) const { for (const Note& n : said) { if (n.a == a) { return true; } } return false; }
	int steps = 0;
	std::string heard;
};
/** One world for all the scenes: building it is most of the work. */
static Meadow& M() { static Meadow m; return m; }
template <class R> static std::pair<R, R> Two(Ability a, const Vec3& at, float yaw, const std::function<R(Meadow&)>& scene) { M().Fresh(at, yaw, a, false); const R x = scene(M()); M().Fresh(at, yaw, a, true); const R y = scene(M()); return {x, y}; }
static Vec3 P(float x, float y) { return Meadow::P(x, y); }

/** How much the overlay has to draw. */
static size_t Drawn(Meadow& m) { static TypeRuler ruler{AB_ROOT}; Screens s; Prefs prefs; for (int i = 0; i < 2; ++i) { s.Frame(0.0166f, m.g, prefs, UiInput(), 16.f / 9.f, &ruler); } return s.canvas.cmds.size(); }

static void Reeds()
{
	{ // Reed Cover: along five clumps, four and a half metres in front of a guard who looks at them.
		const auto creep = [](Meadow& m) { const int id = m.Guard(P(4.5f, 0.f), 180.f); m.Crouch(); m.Wait(0.4f); CHECK(m.g.covered); float worst = 0.f; for (float t = 0.f; t < 2.6f; t += 1.f / 60.f) { Pad p; p.move = {0.f, 1.f, 0.f}; if (m.g.stride.pos.y > P(0.f, 2.6f).y) { p.move = {}; } m.Step(p); worst = std::max(worst, m.F(id).aware ? 2.f : m.F(id).doubt); } return worst; };
		const auto r = Two<float>(Ability::ReedCover, P(0.f, -2.6f), 90.f, creep); std::printf("  Reed Cover: doubt %.2f against %.2f\n", D(r.second), D(r.first)); CHECKM(r.first > 0.25f && r.second < 0.02f, "the reeds hide her no better");
		// Without it, lying still is as good as it always was.
		const auto s = Two<float>(Ability::ReedCover, P(0.f, 0.f), 90.f, [](Meadow& m) { const int id = m.Guard(P(4.5f, 0.f), 180.f); m.Crouch(); m.Wait(0.3f); m.F(id).doubt = 0.f; m.Wait(3.f); return m.F(id).doubt; }); CHECKM(s.first < 0.02f && s.second < 0.02f, "and lying still in them was always enough"); }
	{ // Veiled Cut: out of the reeds at a guard two metres and a half before them.
		struct End { float away; bool hid; };
		const auto cut = [](Meadow& m) { m.Crouch(); m.To(P(0.95f, 0.f), 1.5f, 8.f); const int id = m.Guard(P(2.4f, 0.f), 180.f); m.Wait(0.2f); CHECKM(m.g.mark.way == Way::Hidden, "the takedown should come out of the reeds, way %d", static_cast<int>(m.g.mark.way)); Pad p; p.takedown = true; m.Step(p); m.Wait(2.f); CHECK(!m.F(id).Alive()); float away = 1e9f; for (const float y : {-3.f, -1.5f, 0.f, 1.5f, 3.f}) { away = std::min(away, Dist2D(P(0.f, y), m.g.stride.pos)); } return End{away, m.g.covered && m.g.stride.crouched}; };
		const auto r = Two<End>(Ability::VeiledCut, P(0.f, 0.f), 0.f, cut); std::printf("  Veiled Cut: ends %.0f cm from the reeds against %.0f\n", D(r.second.away), D(r.first.away)); CHECKM(!r.first.hid && r.first.away > 165.f && r.second.hid && r.second.away < 40.f, "she should be back in cover");
		// Travelling in the middle of it still ends where it should.
		{ Meadow& m = M(); m.Fresh(P(0.f, 0.f), 0.f, Ability::VeiledCut, true); m.Crouch(); m.To(P(0.95f, 0.f), 1.5f, 8.f); m.Guard(P(2.4f, 0.f), 180.f); m.Wait(0.2f); Pad p; p.takedown = true; m.Step(p); m.Wait(0.6f); CHECK(m.g.scout.slipT > 0.f); m.Teleport(P(0.f, 40.f)); m.walk.s = m.g.stride; m.Wait(2.f); CHECKM(Dist2D(m.g.stride.pos, P(0.f, 40.f)) < 60.f, "she was pulled back %.0f cm", D(Dist2D(m.g.stride.pos, P(0.f, 40.f)))); }
		// From behind and in the open it is an ordinary takedown.
		const auto b = Two<float>(Ability::VeiledCut, P(1.2f, 0.f), 0.f, [](Meadow& m) { const int id = m.Guard(P(2.6f, 0.f), 0.f); m.Wait(0.2f); CHECK(m.g.mark.way == Way::Behind); Pad p; p.takedown = true; m.Step(p); m.Wait(2.f); CHECK(!m.F(id).Alive()); return m.g.stride.pos.x; }); CHECKM(std::fabs(b.first - b.second) < 1.f, "no step after a takedown from behind"); }
	{ // Roofline: out of the reeds, and up where it says.
		const auto out = [](Meadow& m) { m.Crouch(); m.Wait(0.3f); CHECK(m.g.covered); m.To(P(-2.6f, -3.2f), 3.f); return m.g.scout.exitT; };
		const auto r = Two<float>(Ability::Roofline, P(0.f, 0.f), 180.f, out); CHECKM(r.first <= 0.f && r.second > 4.f, "an exit should be shown for %.1f s", D(r.second));
		Meadow& m = M(); const Scouting s = m.g.scout; std::printf("  Roofline: foot %.0f cm away, %.0f cm up\n", D(Dist2D(s.base, m.g.stride.pos)), D(s.top.z - s.base.z));
		const Vec3 in = Norm(Flat(s.top - s.base)); CHECK(m.To(s.base, 6.f, 45.f)); bool up = false; for (float t = 0.f; t < 8.f && !up; t += 1.f / 60.f) { Pad p; p.move = in; p.jumpHeld = m.g.stride.gait != Gait::Climb; p.jump = p.jumpHeld && static_cast<int>(t * 60.f) % 30 == 0; m.Step(p); up = m.g.stride.grounded && std::fabs(m.g.stride.pos.z - s.top.z) < 25.f; } CHECKM(up, "the exit it shows can not be climbed, she is at %.0f of %.0f", D(m.g.stride.pos.z - s.base.z), D(s.top.z - s.base.z));
		m.Wait(7.f); CHECK(m.g.scout.exitT <= 0.f); }
}

static void Takedowns()
{
	{ // Twin Shadow: three guards who look away from her and from each other, one button pressed twice more.
		const auto chain = [](Meadow& m) { for (const float y : {0.f, 3.2f, 6.4f}) { m.Guard(P(8.f, y), y > 0.f ? 90.f : 0.f); } m.Wait(0.2f); int twin = 0; for (float t = 0.f; t < 2.2f; t += 1.f / 60.f) { Pad p; p.takedown = m.g.mark.id >= 0; twin += m.g.mark.twin ? 1 : 0; m.Step(p); } int down = 0; for (const Fighter& f : m.d.foes) { down += f.Alive() ? 0 : 1; } CHECKM(m.g.book.Has(Ability::TwinShadow) == (twin > 0), "the second mark was shown for %d frames", twin); return down; };
		const auto r = Two<int>(Ability::TwinShadow, P(6.7f, 0.f), 0.f, chain); std::printf("  Twin Shadow: %d down against %d\n", r.second, r.first); CHECKM(r.first == 1 && r.second == 2, "one more and never a third");
		// Too late, too strong or already worried: no second one.
		const auto one = [](float wait, const std::function<void(Fighter&)>& how) { Meadow& m = M(); m.Fresh(P(6.7f, 0.f), 0.f, Ability::TwinShadow, true); const int a = m.Guard(P(8.f, 0.f), 0.f), b = m.Guard(P(8.f, 3.2f), 90.f); how(m.F(b)); m.Wait(0.2f); Pad p; p.takedown = true; m.Step(p); m.Wait(wait); CHECK(!m.F(a).Alive()); m.Step(p); m.Wait(1.2f); return m.F(b).Alive(); };
		CHECKM(!one(0.6f, [](Fighter&) {}), "within the second it works"); CHECKM(one(1.8f, [](Fighter&) {}), "after the second it does not"); CHECKM(one(0.6f, [](Fighter& f) { f.elite = true; }), "nor on an elite"); CHECKM(one(0.6f, [](Fighter& f) { f.doubt = 0.6f; f.mind = Mind::Curious; f.lead = P(12.f, 3.f); }), "nor on one who wonders"); }
	{ // Vanishing Act: over the edge with one, down out of view, and a friend who finds him later.
		struct Look { float first = 0.f, second = 0.f; };
		const auto hunt = [](Meadow& m)
		{
			const Vec3 edge(P(4.f, -16.f).x, P(4.f, -16.f).y, P(0.f, -16.f).z + 300.f);
			const int prey = m.Guard(edge + Vec3(-60.f, 0.f, 0.f), 180.f), mate = m.Guard(P(9.f, -2.f), 90.f);
			m.To(P(6.f, -16.f), 3.f, 40.f); for (float t = 0.f; t < 3.f && m.g.stride.gait != Gait::Ledge; t += 1.f / 60.f) { Pad p; p.move = {-1.f, 0.f, 0.f}; p.jump = t <= 0.f; p.jumpHeld = true; m.Step(p); }
			CHECK(m.g.stride.gait == Gait::Ledge); m.Wait(0.1f); CHECKM(m.g.mark.way == Way::Ledge, "a takedown from the ledge, way %d", static_cast<int>(m.g.mark.way));
			Pad p; p.takedown = true; m.Step(p); m.Wait(1.f); CHECK(!m.F(prey).Alive());
			for (int i = 0; i < 40 && !m.g.stride.grounded; ++i) { Pad q; q.slide = i == 0; q.slideHeld = true; m.Step(q); } CHECKM(m.g.stride.grounded, "she should have dropped"); m.Wait(0.3f);
			// Away with her, and the friend is told where to look, twice.
			m.F(prey).stowed = true; m.Shift(P(0.f, 40.f));
			const auto search = [&]() { m.d.Warn(7000, P(6.f, -8.f), 0.9f); float t = 0.f; while (t < 30.f && m.F(mate).mind == Mind::Search) { m.Step(); t += 1.f / 60.f; } return t; };
			Look l; l.first = search(); l.second = search(); return l;
		};
		const auto r = Two<Look>(Ability::VanishingAct, P(7.f, -16.f), 180.f, hunt); std::printf("  Vanishing Act: they look for %.1f s against %.1f s, and %.1f s the next time\n", D(r.second.first), D(r.first.first), D(r.second.second)); CHECKM(r.first.first > 15.f && r.second.first < 8.f && r.second.second > 15.f, "one short search"); }
	{ // Vanishing Act when a friend up there has noticed: she drops out of his sight, hides, and he gives up sooner.
		const auto lose = [](Meadow& m)
		{
			const Vec3 edge(P(4.f, -16.f).x, P(4.f, -16.f).y, P(0.f, -16.f).z + 300.f);
			const int prey = m.Guard(edge + Vec3(-60.f, 0.f, 0.f), 180.f), mate = m.Guard(edge + Vec3(-430.f, 60.f, 0.f), 0.f);
			m.To(P(6.f, -16.f), 3.f, 40.f); for (float t = 0.f; t < 3.f && m.g.stride.gait != Gait::Ledge; t += 1.f / 60.f) { Pad p; p.move = {-1.f, 0.f, 0.f}; p.jump = t <= 0.f; p.jumpHeld = true; m.Step(p); }
			Pad p; p.takedown = true; m.Step(p); m.Wait(1.f); CHECK(!m.F(prey).Alive());
			Fighter& f = m.F(mate); f.aware = true; f.lead = m.g.stride.pos;
			for (int i = 0; i < 60; ++i) { Pad q; q.slide = i == 0; q.slideHeld = i < 36; m.Step(q); }
			CHECKM(f.aware && f.lost > 0.f, "he should have lost sight of her, %.1f s", D(f.lost));
			m.Shift(P(0.f, 0.f)); m.Crouch();
			float looked = 0.f; for (float t = 0.f; t < 40.f; t += 1.f / 60.f) { m.Step(); looked += !f.aware && f.mind == Mind::Search ? 1.f / 60.f : 0.f; }
			return looked;
		};
		const auto r = Two<float>(Ability::VanishingAct, P(7.f, -16.f), 180.f, lose); std::printf("  Vanishing Act, noticed: he looks for %.1f s against %.1f s\n", D(r.second), D(r.first)); CHECKM(r.first > 15.f && r.second > 3.f && r.second < 8.f, "%.1f s and %.1f s", D(r.first), D(r.second)); }
	{ // Silent Fall: off a block of three metres, a guard round the corner.
		const auto drop = [](Meadow& m, float block, float y, float high) { const Vec3 on(P(block, y).x, P(block, y).y, P(block, y).z + high); m.Shift(on); m.Wait(0.2f); m.Crouch(); CHECKM(m.g.stride.pos.z > on.z - 30.f, "she stands at %.0f", D(m.g.stride.pos.z - on.z)); const int id = m.Guard(P(block + 7.5f, y + 4.2f), 70.f); float worst = 0.f; Pad p; p.move = {1.f, 0.f, 0.f}; bool fell = false; for (float t = 0.f; t < 3.f; t += 1.f / 60.f) { if (!m.g.stride.grounded) { fell = true; p.move = {}; } else if (fell) { p.move = {}; } m.Step(p); if (fell) { worst = std::max(worst, m.F(id).aware ? 2.f : m.F(id).doubt); } } CHECK(fell); return worst; };
		const auto r = Two<float>(Ability::SilentFall, P(0.f, -16.f), 0.f, [&](Meadow& m) { return drop(m, 0.f, -16.f, 300.f); }); std::printf("  Silent Fall: doubt %.2f against %.2f\n", D(r.second), D(r.first)); CHECKM(r.first >= 0.45f && r.second < 0.2f, "the landing should not be heard");
		const auto h = Two<float>(Ability::SilentFall, P(-14.f, 0.f), 0.f, [&](Meadow& m) { return drop(m, -14.f, 0.f, 500.f); }); CHECKM(h.first >= 0.45f && h.second >= 0.45f, "five meters are heard all the same"); }
}

static void Ears()
{
	{ // Listening Post: two men walk behind a wall, one of them in armor.
		struct Told { size_t n; int armor; int steps; };
		const auto listen = [](Meadow& m) { m.Guard(P(-2.f, 14.f), 0.f, Foe::Watchman, 7000, {P(-3.f, 14.f), P(3.f, 14.f)}); m.Guard(P(3.f, 16.f), 0.f, Foe::Bulwark, 7000, {P(3.f, 16.f), P(-3.f, 16.f)}); std::map<int, bool> who; for (float t = 0.f; t < 6.f; t += 1.f / 60.f) { m.Step(); for (const Scouting::Ear& e : m.g.scout.ears) { who[e.id] = e.armor; const Fighter& f = m.F(e.id); if (Dist2D(e.pos, f.pos) > 90.f || e.armor != (f.kind == Foe::Bulwark)) { CHECKM(false, "heard %.0f cm from where he is, armor %d", D(Dist2D(e.pos, f.pos)), e.armor ? 1 : 0); break; } } } Told t{who.size(), 0, m.steps}; for (const auto& [id, armor] : who) { t.armor += armor ? 1 : 0; } return t; };
		const auto r = Two<Told>(Ability::ListeningPost, P(0.f, 9.f), 90.f, listen); std::printf("  Listening Post: hears %zu, %d in armor, %d steps against %zu and %d\n", r.second.n, r.second.armor, r.second.steps, r.first.n, r.first.steps); CHECK(r.first.n == 0 && r.first.steps == 0 && r.second.n == 2 && r.second.armor == 1 && r.second.steps >= 4);
		// Boots and armor sound different, and her own steps drown both.
		const Event boots{Ev::Footstep, {}, {}, 0, 0, 0.f, "boots"}, armor{Ev::Footstep, {}, {}, 0, 0, 0.f, "armor"}; const Heard a = Hear(boots, M().d), b = Hear(armor, M().d); CHECKM(a.sound >= 0 && b.sound >= 0 && a.sound != b.sound, "sounds %d and %d", a.sound, b.sound);
		M().To(P(0.f, 6.f), 0.5f); CHECK(M().g.scout.ears.empty()); }
	{ // Lookout: five metres up, the first of a patrol in the middle of the view.
		const auto look = [](Meadow& m, float high) { const Vec3 on(P(-14.f, 0.f).x, P(-14.f, 0.f).y, P(-14.f, 0.f).z + high); if (high > 0.f) { m.Shift(on); } const int a = m.Guard(P(12.f, 0.f), 90.f), b = m.Guard(P(12.f, 3.f), 90.f); for (float t = 0.f; t < 1.5f; t += 1.f / 60.f) { const Vec3 to = m.F(a).pos + Vec3(0.f, 0.f, 145.f) - m.g.lens.eye; m.g.lens.yaw = DirYaw(to); m.g.lens.pitch = std::atan2(to.z, Len2D(to)) / kDeg; m.Step(); } CHECKM(m.F(b).tagged <= 0.f, "only the leader is marked"); return m.F(a).tagged; };
		const auto r = Two<float>(Ability::Lookout, P(-4.f, 0.f), 0.f, [&](Meadow& m) { return look(m, 500.f); }); std::printf("  Lookout: marked for %.0f s against %.0f\n", D(r.second), D(r.first)); CHECK(r.first <= 0.f && r.second > 55.f);
		// Whoever keeps looking at him keeps him marked, and is told once.
		{ Meadow& k = M(); const int id = k.d.foes[0].id; k.said.clear(); for (float t = 0.f; t < 30.f; t += 1.f / 60.f) { const Vec3 to = k.F(id).pos + Vec3(0.f, 0.f, 145.f) - k.g.lens.eye; k.g.lens.yaw = DirYaw(to); k.g.lens.pitch = std::atan2(to.z, Len2D(to)) / kDeg; k.Step(); } CHECKM(k.F(id).tagged > 45.f && !k.Said("Leader marked"), "%.0f s left, told again %d", D(k.F(id).tagged), k.Said("Leader marked")); }
		// It stays while he walks, and the overlay shows it through a wall.
		Meadow& m = M(); const size_t with = Drawn(m); m.d.foes[0].tagged = 0.f; const size_t less = Drawn(m); CHECKM(with > less, "%zu commands with the mark and %zu without", with, less);
		m.g.scout.ears.push_back({1, m.F(m.d.foes[0].id).pos, true, 1.f}); const size_t ear = Drawn(m); CHECKM(ear > less, "a step behind a wall is not drawn"); m.g.scout.ears.clear();
		m.g.scout.exitT = 5.f; m.g.scout.base = m.g.scout.top = m.F(m.d.foes[0].id).pos; CHECKM(Drawn(m) > less, "the way up is not drawn"); m.g.scout.exitT = 0.f;
		const auto low = Two<float>(Ability::Lookout, P(-4.f, 0.f), 0.f, [&](Meadow& w) { return look(w, 0.f); }); CHECKM(low.first <= 0.f && low.second <= 0.f, "from the ground there is no overview"); }
}

static void Roads()
{
	Meadow& m = M();
	CHECKM(m.g.crossings.size() > 10, "%zu crossings", m.g.crossings.size());
	{ // Hoofprint: the prints leave the crossing by the arm that leads to the nearest garrison, until somebody else rides past.
		size_t at = 0; for (size_t i = 0; i < m.g.crossings.size(); ++i) { if (Dist2D(m.g.crossings[i].pos, Vec3(94000.f, 64000.f, 0.f)) < Dist2D(m.g.crossings[at].pos, Vec3(94000.f, 64000.f, 0.f))) { at = i; } }
		const Crossroad c = m.g.crossings[at]; const Vec3 stand(c.pos.x + 100.f, c.pos.y, c.pos.z + 40.f);
		const auto way = [&](Meadow& w) { Vec3 sum; for (const Vec3& p : w.g.prints) { if (Dist2D(p, c.pos) < 2500.f) { sum += Flat(p - c.pos); } } return Len(sum) > 1.f ? Norm(sum) : Vec3(); };
		const auto r = Two<Vec3>(Ability::Hoofprint, stand, 0.f, [&](Meadow& w) { w.Wait(1.2f); return way(w); }); CHECKM(Len(r.first) < 0.1f, "prints without the skill"); CHECK(Len(r.second) > 0.9f && m.Said("Hoofprints"));
		const Outpost* o = &m.world.outposts[0]; for (const Outpost& k : m.world.outposts) { if (Dist2D(k.pos, c.pos) < Dist2D(o->pos, c.pos)) { o = &k; } }
		Vec3 best = c.arms[0]; for (const Vec3& a : c.arms) { if (Dot(a, Norm(Flat(o->pos - c.pos))) > Dot(best, Norm(Flat(o->pos - c.pos)))) { best = a; } } CHECKM(Dot(best, r.second) > 0.97f, "they lead %.0f and the garrison lies %.0f", D(DirYaw(r.second)), D(DirYaw(o->pos - c.pos)));
		std::printf("  Hoofprint: prints lead %.0f degrees\n", D(DirYaw(r.second)));
		for (const Vec3& a : c.arms) { m.g.Rode(c.pos + a * 300.f, a); m.Wait(0.8f); CHECKM(Dot(way(m), a) > 0.97f, "after a rider to %.0f they lead %.0f", D(DirYaw(a)), D(DirYaw(way(m)))); }
		for (const Crossroad& k : m.g.crossings) { m.Shift(k.pos + Vec3(0.f, 0.f, 40.f)); m.Wait(0.6f); int n = 0; for (const Vec3& p : m.g.prints) { n += Dist2D(p, k.pos) < 2500.f ? 1 : 0; } CHECKM(n >= 3, "%d prints at the crossing %.0f %.0f", n, D(k.pos.x), D(k.pos.y)); m.d.foes.clear(); }
		m.Shift(P(0.f, 0.f)); m.Wait(0.8f); CHECK(m.g.prints.empty()); }
	{ // Old Maps: a found note, the end of a road nobody sees, a moment to compare.
		CHECKM(m.g.buried.size() >= 4, "%zu buried roads", m.g.buried.size());
		for (const Buried& b : m.g.buried) { const Thing& t = m.world.things[static_cast<size_t>(b.thing)]; CHECKM(t.kind == ThingKind::HiddenShrine && Dist2D(b.way.back(), t.pos) < 100.f && b.way.size() > 10, "%s ends at %s", b.id.c_str(), t.id.c_str()); bool note = false; for (const Thing& n : m.world.things) { note = note || (n.kind == ThingKind::Discovery && n.region == b.region); } CHECKM(note, "no note shows %s", b.id.c_str()); Nav nav{m.world}; std::vector<Vec3> way; CHECKM(nav.Path(b.way[0] + Vec3(0.f, 0.f, 30.f), t.pos, way, 220.f, 250000), "%s cannot be walked", b.id.c_str()); }
		const Buried b = m.g.buried[0];
		const auto compare = [&](bool note) { return [&b, note](Meadow& w) { if (note) { w.g.prog.notes.insert("note-tea"); } w.d.foes.clear(); w.Wait(0.6f); const int before = static_cast<int>(w.g.prints.size()); w.Wait(1.4f); CHECK((w.g.prog.buried.count(b.id) > 0) == w.Said("A buried road")); return static_cast<int>(w.g.prints.size()) - before; }; };
		const auto r = Two<int>(Ability::OldMaps, b.way[0], 0.f, compare(true)); std::printf("  Old Maps: %d marks on the ground against %d\n", r.second, r.first); CHECK(r.first <= 0 && r.second > 8);
		Progress p; SkillBook book; book.Bind(&m.g.graph); std::string err; CHECK(DecodeSave(m.g.SaveText(), p, book, err)); CHECK(p.buried.count(b.id) == 1);
		// Once the shrine is found the marks are gone.
		m.g.prog.hidden.insert(m.world.things[static_cast<size_t>(b.thing)].id); m.Wait(0.8f); CHECK(m.g.prints.empty());
		const auto none = Two<int>(Ability::OldMaps, b.way[0], 0.f, compare(false)); CHECKM(none.second <= 0, "without a map there is nothing to compare"); }
}

int main()
{
	Reeds();
	Takedowns();
	Ears();
	Roads();
	return Done("scout");
}
