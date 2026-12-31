#include "ab/Game.h"
#include <algorithm>

// The courses that end with a weapon: marks to shoot at, flags to climb past, waves, and lamps that have an order. What stands where is in SourceKit.h and in the regions.
namespace ab
{
namespace
{
constexpr float kGust = 460.f;            // cm/s2 that the wind of a course pushes a shot aside
constexpr float kLit = 0.62f, kDark = 0.26f;
constexpr size_t kTunes[] = {3, 4, 5};    // lamps in the three rounds
/** How near `p` comes to the way from `a` to `b`. */
float Off(const Vec3& a, const Vec3& b, const Vec3& p)
{
	const Vec3 d = b - a;
	const float l = Dot(d, d);
	return Dist(p, l > 1.f ? a + d * Clamp01(Dot(p - a, d) / l) : a);
}
} // namespace

bool Game::StartCourse(const Thing& t)
{
	const SourceDef* s = nullptr;
	for (const SourceDef& o : quests.sources) { if (!o.stone.empty() && o.stone == t.id) { s = &o; } }
	if (!s) { return false; }
	trial = Trial();
	FoldRoads(true);
	trial.id = t.id; trial.source = s->id; trial.limit = s->seconds;
	if (s->kind == Found::Marksman)
	{
		Weapon fires = prog.ranged != Weapon::Count ? prog.ranged : IsRanged(prog.slots[0]) ? prog.slots[0] : IsRanged(prog.slots[1]) ? prog.slots[1] : Weapon::Count;
		const bool loud = s->rule == "silent" && fires != Weapon::Count && GetRanged(fires).style == Style::Musket;
		float far = 0.f;
		for (const Target& o : s->targets) { far = std::max(far, Dist(o.at, s->mark) + Len(o.swing)); }
		const bool near_ = fires != Weapon::Count && far > GetRanged(fires).reach * 1.05f;
		if (fires == Weapon::Count || loud || near_) { fires = trial.loan = Weapon::StreetShortbow; }
		trial.down.assign(s->targets.size(), 0);
		if (const Ammo a = GetRanged(fires).ammo; a != Ammo::None)
		{
			trial.had = prog.quiver.Of(a);
			if (duel.Fill(a, 99, std::min(duel.Room(a), std::max(10, static_cast<int>(s->targets.size()) * 3))) > 0) { trial.lent = a; }
		}
		if (trial.loan != Weapon::Count) { ApplyLoadout(); Say(NoteKind::Toast, "A bow is lent to you", loud ? "Yours can be heard. This one stays here." : near_ ? "Yours does not carry that far. This one stays here." : "It stays here when you are done."); }
	}
	else if (s->how == TrialKind::Fight)
	{
		for (const Encounter& e : world->encounters)
		{
			if (e.id != s->encounter) { continue; }
			const size_t n = e.foes.size();
			for (size_t i = 0; i < 3; ++i) { trial.waves.emplace_back(e.foes.begin() + static_cast<std::ptrdiff_t>(i * n / 3), e.foes.begin() + static_cast<std::ptrdiff_t>((i + 1) * n / 3)); }
		}
		trial.gap = 1.2f;
	}
	else if (s->how == TrialKind::Puzzle) { trial.beat = 1.2f; trial.roll = Rng{static_cast<uint32_t>(std::fmod(prog.seconds, 1e6) * 60.0) + 7u}; }
	else { trial.race = true; trial.course.assign(s->course.begin() + 1, s->course.end()); }
	// Whoever stands at the stone needs nobody to tell him about it. From here on it is in the journal.
	if (!quests.State(s->id)) { quests.Start(s->id); }
	Say(NoteKind::Title, s->title, t.text);
	return true;
}

float Game::CourseWay() const { return std::sin(trial.t * 0.7f) >= 0.f ? 1.f : -1.f; }

std::string Game::TrialLine() const
{
	const Thing* t = world->FindThing(trial.id);
	const std::string name = t ? t->name : "Trial";
	const SourceDef* s = Course();
	if (s && s->kind == Found::Marksman)
	{
		std::string line = name + ", " + std::to_string(std::count(trial.down.begin(), trial.down.end(), 1)) + " of " + std::to_string(trial.down.size());
		if (s->rule == "wind") { line += CourseWay() > 0.f ? ", wind to the right" : ", wind to the left"; }
		if (s->rule == "silent") { line += ", " + std::to_string(std::max(0, 2 - trial.misses)) + " misses left"; }
		return line;
	}
	if (s && s->how == TrialKind::Puzzle) { return name + (trial.shown < trial.tune.size() || trial.tune.empty() ? ", watch the lamps" : ", light " + std::to_string(trial.played + 1) + " of " + std::to_string(trial.tune.size())); }
	if (trial.race) { return name + ", flag " + std::to_string(trial.mark + 1) + " of " + std::to_string(trial.course.size()); }
	return name + ", wave " + std::to_string(std::max(trial.wave, 1)) + " of 3";
}

/** The wind of a course takes hold of every shot in the air. */
void Game::CourseWind(float dt)
{
	const SourceDef* s = Course();
	if (!s || s->rule != "wind" || s->targets.empty()) { return; }
	const Vec3 side = YawRight(DirYaw(s->targets[0].at - s->mark)) * (kGust * CourseWay());
	for (Shot& shot : duel.shots) { if (shot.hero && shot.arm != Weapon::Count && !shot.home) { shot.vel += side * (dt * duel.MotionScale()); } }
}

int Game::CourseTick(float dt, std::string& why)
{
	const SourceDef* s = Course();
	if (!s) { why = "The stone is silent."; return -1; }
	if (s->kind == Found::Marksman)
	{
		if (Dist2D(stride.pos, s->mark) > kMarkWide || std::fabs(stride.pos.z - s->mark.z) > 300.f) { why = "You left the mark."; return -1; }
		CourseWind(dt);
		// Whoever has a small pouch has shot it empty long before the time is up. There is a box beside the stone, and it is his own again afterwards.
		if (const Weapon w = duel.hero.Current(); IsRanged(w))
		{
			const Ammo a = GetRanged(w).ammo;
			if (a != Ammo::None && (trial.lent == Ammo::None || trial.lent == a) && prog.quiver.Of(a) == 0 && duel.Fill(a, 5) > 0) { trial.lent = a; }
		}
		// Every shot is followed from where it was. One that is gone has flown on a little before it struck something.
		std::vector<Trial::Flight> now;
		for (const Shot& shot : duel.shots) { if (shot.hero && shot.arm != Weapon::Count && !shot.lure && shot.wait <= 0.f) { now.push_back({shot.id, shot.pos, shot.vel, false}); } }
		const auto Strike = [&](const Vec3& a, const Vec3& b)
		{
			int best = -1;
			float gap = kTargetWide;
			for (size_t i = 0; i < s->targets.size(); ++i) { const float d = Off(a, b, TargetAt(s->targets[i], trial.t)); if (!trial.down[i] && d < gap) { gap = d; best = static_cast<int>(i); } }
			if (best < 0) { return false; }
			const size_t hit = static_cast<size_t>(best);
			const Vec3 at = TargetAt(s->targets[hit], trial.t);
			events.push_back({Ev::PropBroken, at - Vec3(0.f, 0.f, 90.f), Norm(b - a), 0, 0, 0.f, "mark"});
			const int down = static_cast<int>(std::count(trial.down.begin(), trial.down.end(), 1));
			if (s->rule == "order" && s->targets[hit].order != down + 1)
			{
				std::fill(trial.down.begin(), trial.down.end(), static_cast<char>(0));
				Say(NoteKind::Toast, "Not that one yet", "They all hang again.");
				return true;
			}
			trial.down[hit] = 1;
			const int left = static_cast<int>(trial.down.size()) - down - 1;
			if (left > 0) { Say(NoteKind::Toast, "Hit", std::to_string(left) + " to go"); }
			return true;
		};
		for (Trial::Flight& f : now)
		{
			const auto was = std::find_if(trial.flights.begin(), trial.flights.end(), [&f](const Trial::Flight& o) { return o.id == f.id; });
			const Vec3 from = was == trial.flights.end() ? f.pos - f.vel * dt : was->pos;
			f.told = (was != trial.flights.end() && was->told) || Strike(from, f.pos);
		}
		for (const Trial::Flight& f : trial.flights)
		{
			if (std::any_of(now.begin(), now.end(), [&f](const Trial::Flight& o) { return o.id == f.id; }) || f.told) { continue; }
			const Vec3 to = f.pos + f.vel * std::max(dt, 1.f / 60.f);
			const RayHit wall = probe->Ray(f.pos, to);
			if (!Strike(f.pos, wall.hit ? wall.pos : to)) { ++trial.misses; }
		}
		trial.flights = std::move(now);
		for (size_t i = 0; i < s->targets.size(); ++i) { if (!trial.down[i]) { duel.hung.push_back(TargetAt(s->targets[i], trial.t)); } }
		if (std::all_of(trial.down.begin(), trial.down.end(), [](char c) { return c != 0; })) { return 1; }
		if (s->rule == "silent")
		{
			if (std::any_of(events.begin(), events.end(), [](const Event& e) { return e.type == Ev::Report; })) { why = "They heard that in the next street."; return -1; }
			if (trial.misses > 2) { why = "Three misses. Somebody is looking up."; return -1; }
		}
		return 0;
	}
	if (Dist2D(stride.pos, s->mark) > 15000.f) { why = "You left the course."; return -1; }
	if (s->how == TrialKind::Puzzle)
	{
		if (Dist2D(stride.pos, s->mark) > 5000.f) { why = "You left the lamps."; return -1; }
		const size_t many = s->course.size() - 1;
		if (trial.shown >= trial.tune.size() && !trial.tune.empty()) { trial.beat = std::max(0.f, trial.beat - dt); if (trial.beat <= 0.f) { trial.glow = -1; } return trial.played >= kTunes[2] ? 1 : 0; }
		if ((trial.beat -= dt) > 0.f) { return 0; }
		if (trial.tune.empty()) { trial.tune.push_back(static_cast<int>(trial.roll.F() * static_cast<float>(many)) % static_cast<int>(many)); while (trial.tune.size() < kTunes[0]) { trial.tune.push_back((trial.tune.back() + 1 + static_cast<int>(trial.roll.F() * static_cast<float>(many - 1))) % static_cast<int>(many)); } }
		// Light and dark in turn. The last one goes out before he may begin.
		if (trial.glow >= 0) { trial.glow = -1; trial.beat = kDark; ++trial.shown; if (trial.shown >= trial.tune.size()) { Say(NoteKind::Toast, "Your turn", "The same lamps, in the same order."); } }
		else { trial.glow = trial.tune[trial.shown]; trial.beat = kLit; const Vec3 at = s->course[static_cast<size_t>(trial.glow) + 1]; events.push_back({Ev::Reveal, at + Vec3(0.f, 0.f, 120.f), {}, 0, 0, 0.f, ""}); }
		return 0;
	}
	const Vec3& f = trial.course[trial.mark];
	const bool climb = s->how == TrialKind::Climb;
	if (Dist2D(stride.pos, f) < (climb ? 240.f : 500.f) && std::fabs(stride.pos.z - f.z) < (climb ? 220.f : 350.f))
	{
		if (++trial.mark >= trial.course.size()) { return 1; }
		Say(NoteKind::Toast, "Flag " + std::to_string(trial.mark), std::to_string(trial.course.size() - trial.mark) + " to go");
	}
	return 0;
}

void Game::CoursePrompt()
{
	const SourceDef* s = Course();
	if (!s || s->kind != Found::Trial || s->how != TrialKind::Puzzle || trial.tune.empty() || trial.shown < trial.tune.size()) { return; }
	float best = 210.f;
	for (size_t i = 1; i < s->course.size(); ++i)
	{
		const float d = Dist2D(stride.pos, s->course[i]);
		if (d < best && std::fabs(stride.pos.z - s->course[i].z) < 260.f) { best = d; prompt = {Verb::Touch, static_cast<int>(i) - 1, "Light the lamp"}; }
	}
}

void Game::CourseTouch(int lamp)
{
	const SourceDef* s = Course();
	if (!s || trial.shown < trial.tune.size() || trial.played >= trial.tune.size()) { return; }
	trial.glow = lamp; trial.beat = 0.5f;
	events.push_back({Ev::Reveal, s->course[static_cast<size_t>(lamp) + 1] + Vec3(0.f, 0.f, 120.f), {}, 0, 0, 0.f, ""});
	if (trial.tune[trial.played] != lamp)
	{
		Say(NoteKind::Denied, s->title, "Not that one. Watch again.");
		trial.shown = trial.played = 0; trial.beat = 1.f; trial.glow = -1;
		return;
	}
	if (++trial.played < trial.tune.size() || trial.tune.size() >= kTunes[2]) { return; }
	// One more lamp each round, and never the same one twice running.
	const int many = static_cast<int>(s->course.size()) - 1;
	trial.tune.push_back((trial.tune.back() + 1 + static_cast<int>(trial.roll.F() * static_cast<float>(many - 1))) % many);
	trial.shown = trial.played = 0; trial.beat = 1.f; trial.glow = -1;
	Say(NoteKind::Toast, "Right", "Now " + std::to_string(trial.tune.size()) + " of them.");
}

void Game::Twists()
{
	for (const SourceDef& s : quests.sources)
	{
		if (s.twist.empty() || twisted.count(s.id) || !quests.Active(s.id)) { continue; }
		bool on = false;
		std::string who = HunterOf(s.region);
		if (!s.hunter.empty()) { for (const Party& p : roads.parties) { on = on || (p.band == Band::Hunter && p.region == s.region && p.out && p.alarm > 0.f); } }
		else { for (const Fighter& f : duel.foes) { if (f.Alive() && f.aware && f.encounter >= 0 && f.encounter < static_cast<int>(world->encounters.size()) && world->encounters[static_cast<size_t>(f.encounter)].id == s.encounter) { on = true; who = world->encounters[static_cast<size_t>(f.encounter)].name; break; } } }
		if (on) { twisted.insert(s.id); Say(NoteKind::Talk, who, s.twist); }
	}
}
} // namespace ab
