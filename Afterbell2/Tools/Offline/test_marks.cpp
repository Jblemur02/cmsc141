// Ranged weapons in the whole game: the keys, the camera at the shoulder, the first bow, who hands out the rest, what is sold, and the soldiers who fire back.
//   test_marks hands | ways | posts
#include "rig.h"
#include "ab/Prefs.h"
#include <cstring>
using namespace ab;

namespace
{
/** Plays through keys and buttons, so the pairs on a gamepad are tested too. */
struct Street : Rig
{
	Prefs prefs;
	Controls keys;
	Hands hands;
	std::map<Ev, int> count;
	std::vector<Event> log;

	Street() { g.NewGame(); g.SkipIntro(); g.view = {}; Run(0.3f); }
	bool& Key(Bind b) { return hands.down[static_cast<int>(b)]; }
	void Step(const Vec3& walk_ = {})
	{
		prefs.Apply(g.view);
		Pad p = keys.Read(1.f / 60.f, hands, g, prefs);
		if (Len2D(walk_) > 0.f) { p.move = walk_; }
		Tick(p);
		for (const Event& e : g.events) { ++count[e.type]; log.push_back(e); }
		g.events.clear();
		hands.mouseX = hands.mouseY = hands.lookX = hands.lookY = 0.f;
	}
	void For(float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { Step(); } }
	void Tap(Bind b, float after = 0.05f) { Key(b) = true; Step(); Key(b) = false; For(after); }
	/** Turns the view the way a mouse would, until the middle of the screen is on a point. */
	void See(const Vec3& at)
	{
		for (int i = 0; i < 90; ++i)
		{
			const Vec3 to = at - g.lens.eye;
			const float side = Wrap180(DirYaw(to) - g.lens.yaw), up = std::atan2(to.z, Len2D(to)) / kDeg - g.lens.pitch;
			if (std::fabs(side) < 0.03f && std::fabs(up) < 0.03f && i > 4) { break; }
			const float fine = 0.09f * (g.Aiming() ? prefs.Get(Opt::AimSpeed) : 1.f);
			hands.mouseX = side / fine; hands.mouseY = up / fine;
			Step();
		}
	}
	/** Moves her without a journey, so that nobody forgets anything. */
	void Warp(const Vec3& to, float yaw)
	{
		Vec3 p = to; p.z = world.Ground(to + Vec3(0.f, 0.f, 200.f), 900.f);
		g.stride.Reset(p, yaw); walk.s = g.stride; g.lens.Snap(p, yaw); d.hero.pos = p; d.hero.yaw = yaw;
	}
	int Of(Ammo a) const { return g.prog.quiver.Of(a); }
	void Own(Weapon w, int rounds) { g.prog.Grant(w); g.atShrine = "here"; CHECKM(g.Equip(2, w), "cannot equip %s", GetWeapon(w).name); g.atShrine.clear(); g.prog.quiver.Of(GetRanged(w).ammo) = rounds; }
	int Put(Foe k, const Vec3& at, float yaw, bool aware = false)
	{
		const int id = d.AddFoe(k, OnLand(at.x / kM, at.y / kM), yaw, -1);
		d.Find(id)->aware = aware;
		return id;
	}
	/** The open stretch of the first street, looking down it. */
	void Range_() { Teleport(OnLand(300.f, 100.f), 90.f); For(0.5f); Clear(60.f); d.foes.clear(); }
};

void Keys()
{
	Street r;
	Game& g = r.g;
	Hero& h = r.d.hero;
	// Nothing to draw yet. The first rest changes that.
	r.Tap(Bind::Ranged);
	CHECK(!h.drawn && r.Of(Ammo::Arrow) == 0 && !g.prog.Owns(Weapon::StreetShortbow));
	CHECK(r.Touch("shrine-crownreach", Verb::Rest));
	g.atShrine.clear();
	CHECKM(g.prog.Owns(Weapon::StreetShortbow) && g.prog.ranged == Weapon::StreetShortbow && r.Of(Ammo::Arrow) == 12, "%d arrows", r.Of(Ammo::Arrow));
	CHECK(r.Said(NoteKind::Title, "Street Shortbow is yours") == 1 && r.Said(NoteKind::Toast, "12 arrows") == 1);
	CHECK(g.prog.slots[0] == Weapon::Refrain && g.prog.slots[1] == Weapon::Count);
	// A shrine tops up to a dozen and never takes away. The bow is given once.
	r.d.quiver->Of(Ammo::Arrow) = 5; r.For(1.f);
	CHECK(r.Touch("shrine-crownreach", Verb::Rest) && r.Of(Ammo::Arrow) == 12); g.atShrine.clear();
	r.d.quiver->Of(Ammo::Arrow) = 20; r.For(1.f);
	CHECK(r.Touch("shrine-crownreach", Verb::Rest) && r.Of(Ammo::Arrow) == 20 && r.Said(NoteKind::Title, "Street Shortbow is yours") == 1); g.atShrine.clear();

	r.Range_();
	r.Tap(Bind::Ranged, 0.5f);
	CHECK(h.drawn && h.Current() == Weapon::StreetShortbow);
	// Guard looks along the bow: the view comes in over her right shoulder and narrows.
	const float wide = g.lens.fov, far = g.lens.distance, turned = h.yaw;
	r.Key(Bind::Guard) = true; r.For(0.8f);
	const Vec3 out = g.lens.eye - g.stride.pos;
	const float side = Dot(out, YawRight(g.lens.yaw)), back = -Dot(Flat(out), YawDir(g.lens.yaw));
	std::printf("  camera: %.0f cm behind her at %.0f degrees, then %.0f cm behind and %.0f to the right at %.0f degrees\n", far, wide, back, side, g.lens.fov);
	CHECK(h.act == Act::Aim && g.Aiming() && side > 35.f && side < 95.f && back < far * 0.62f && g.lens.fov < wide - 6.f);
	CHECKM(h.act != Act::Guard, "%s", "aiming is not guarding");
	// F looks past the other side and stays there. A heavy attack does not happen.
	r.Tap(Bind::Heavy, 0.8f);
	CHECKM(Dot(g.lens.eye - g.stride.pos, YawRight(g.lens.yaw)) < -35.f && h.act == Act::Aim, "%s", "left shoulder");
	r.Tap(Bind::Heavy, 0.8f);
	CHECK(Dot(g.lens.eye - g.stride.pos, YawRight(g.lens.yaw)) > 35.f);
	// The mouse turns slower while she aims, by the share in the options.
	const auto Turned = [&](float speed) { r.prefs.Set(Opt::AimSpeed, speed); const float y0 = g.lens.yaw; r.hands.mouseX = 100.f; r.Step(); return Wrap180(g.lens.yaw - y0); };
	const float slow = Turned(0.4f), quick = Turned(1.f);
	CHECKM(slow > 2.f && std::fabs(quick / slow - 2.5f) < 0.1f, "%.2f and %.2f degrees", slow, quick);
	r.prefs.Set(Opt::AimSpeed, 0.7f);
	// She walks on while she aims, and faces what she looks at.
	const Vec3 from = g.stride.pos;
	for (int i = 0; i < 60; ++i) { r.Step(YawRight(g.lens.yaw)); }
	CHECKM(Dist2D(from, g.stride.pos) > 60.f && std::fabs(Wrap180(h.yaw - g.lens.yaw)) < 8.f, "%.0f cm", Dist2D(from, g.stride.pos));
	(void)turned;
	// Light pulls and looses. The arrow leaves, sticks in the ground and can be picked up again.
	r.See(g.stride.pos + YawDir(g.lens.yaw) * 1100.f);
	const int had = r.Of(Ammo::Arrow);
	r.Key(Bind::Light) = true; r.For(1.0f);
	CHECKM(h.aim.pull >= 1.f && r.Of(Ammo::Arrow) == had, "pull %.2f", h.aim.pull);
	r.Key(Bind::Light) = false; r.For(1.2f);
	CHECK(r.count[Ev::Loose] == 1 && r.Of(Ammo::Arrow) == had - 1 && r.count[Ev::Stick] == 1 && r.d.lodged.size() == 1);
	r.Key(Bind::Guard) = false; r.For(1.4f);
	CHECKM(h.act == Act::Free && std::fabs(g.lens.fov - wide) < 2.f && std::fabs(g.lens.distance - far) < 40.f, "act %d, %.0f degrees, %.0f cm", static_cast<int>(h.act), g.lens.fov, g.lens.distance);
	if (!r.d.lodged.empty()) { r.Teleport(r.d.lodged[0].pos + Vec3(0.f, 0.f, 40.f)); r.For(0.8f); }
	CHECKM(r.Of(Ammo::Arrow) == had && r.count[Ev::Pick] == 1, "%d of %d arrows, %zu lie there", r.Of(Ammo::Arrow), had, r.d.lodged.size());
	// Z again puts the bow away, and the blade is where it was. Swapping does the same.
	r.Tap(Bind::Ranged, 0.5f);
	CHECK(!h.drawn && h.Current() == Weapon::Refrain);
	r.Key(Bind::Guard) = true; r.For(0.4f);
	CHECK(h.act == Act::Guard && !g.Aiming());
	r.Key(Bind::Guard) = false; r.For(0.4f);
	// The view starts on the side that the options name.
	r.prefs.Set(Opt::Shoulder, 1.f);
	r.Tap(Bind::Ranged, 0.5f); r.Key(Bind::Guard) = true; r.For(0.8f);
	CHECK(Dot(g.lens.eye - g.stride.pos, YawRight(g.lens.yaw)) < -35.f);
	r.Key(Bind::Guard) = false; r.For(0.4f);
}

void Hit()
{
	// What the middle of the screen is on is what gets hit, from the real camera and at three distances.
	for (const float away : {900.f, 1800.f, 3000.f})
	{
		Street r;
		r.Range_();
		r.Own(Weapon::StreetShortbow, 12);
		r.prefs.Set(Opt::AimAssist, 0.f);
		const Vec3 at = r.g.stride.pos + YawDir(90.f) * away;
		const int id = r.Put(Foe::Bulwark, at, 90.f);
		Fighter* f = r.d.Find(id);
		f->act = Act::Dormant; f->hp = f->maxHp = 900.f;
		r.Tap(Bind::Ranged, 0.4f);
		r.Key(Bind::Guard) = true; r.For(0.5f);
		f = r.d.Find(id); f->act = Act::Reel; f->hold = 90.f;
		r.See(f->pos + Vec3(0.f, 0.f, 110.f));
		r.Key(Bind::Light) = true; r.For(1.2f);
		r.See(r.d.Find(id)->pos + Vec3(0.f, 0.f, 110.f));
		CHECKM(r.d.foresight.foe == id, "at %.0f m the reticle knows foe %d", away / kM, r.d.foresight.foe);
		r.Key(Bind::Light) = false; r.For(1.2f);
		CHECKM(r.d.Find(id) && r.d.Find(id)->hp < 900.f, "%.0f m: untouched", away / kM);
	}
	// Coming up from a lock, the view turns to the locked foe once, if the options allow it.
	for (const float help : {0.f, 1.f})
	{
		Street r;
		r.Range_();
		r.Own(Weapon::StreetShortbow, 12);
		r.prefs.Set(Opt::AimAssist, help);
		const int id = r.Put(Foe::Halberdier, r.g.stride.pos + YawDir(70.f) * 1200.f, 270.f, true);
		r.Tap(Bind::Ranged, 0.4f);
		r.g.lock.id = id; r.g.lens.yaw = 95.f;
		r.d.Find(id)->act = Act::Reel; r.d.Find(id)->hold = 60.f;
		// A lock turns the view by itself, so the pull is measured from the moment the weapon comes up.
		r.Key(Bind::Guard) = true; r.For(0.4f);
		const float off = std::fabs(Wrap180(DirYaw(r.d.Find(id)->pos - r.g.lens.eye) - r.g.lens.yaw));
		CHECKM(help > 0.f ? off < 4.f : off > 8.f, "assist %.0f leaves %.1f degrees", help, off);
	}
}

void Load()
{
	Street r;
	Game& g = r.g;
	Hero& h = r.d.hero;
	r.Range_();
	r.Own(Weapon::GateMusket, 6);
	const auto Undone = [&] { return static_cast<int>(g.prog.quiver.undone[static_cast<int>(Weapon::GateMusket)]); };
	r.Tap(Bind::Ranged, 0.5f);
	r.Key(Bind::Guard) = true; r.For(1.4f);
	r.Tap(Bind::Light, 0.3f);
	CHECK(r.count[Ev::Report] == 1 && Undone() == 4 && r.Of(Ammo::Shot) == 5);
	CHECKM(g.lens.trauma > 0.f || h.aim.recover > 0.f, "%s", "it kicks");
	// R loads. Swapping away in the middle keeps what is done, and so does a save.
	r.For(0.6f);
	r.Key(Bind::Guard) = false; r.For(0.3f);
	CHECK(g.prompt.verb == Verb::None);
	r.Tap(Bind::Interact, 1.7f);
	const int left = Undone();
	CHECKM(h.act == Act::Reload && left > 0 && left < 4, "act %d, %d stages left", static_cast<int>(h.act), left);
	r.Tap(Bind::Swap, 0.5f);
	CHECKM(h.Current() == Weapon::Refrain && Undone() == left, "%d", Undone());
	std::string err;
	CHECK(g.LoadGame(g.SaveText(), "", err)); r.For(0.5f);
	CHECKM(Undone() == left && r.Of(Ammo::Shot) == 5 && g.prog.ranged == Weapon::GateMusket, "%d stages after loading", Undone());
	r.Tap(Bind::Ranged, 0.5f);
	const float t0 = r.time;
	r.Tap(Bind::Interact);
	while (Undone() > 0 && r.time - t0 < 6.f) { r.Step(); }
	const float rest = r.time - t0;
	CHECKM(Undone() == 0 && rest < 2.4f, "the rest took %.2f s", rest);
	// A full reload for comparison.
	g.prog.quiver.undone[static_cast<int>(Weapon::GateMusket)] = 4;
	r.For(0.3f);
	const float t1 = r.time;
	r.Tap(Bind::Interact);
	while (Undone() > 0 && r.time - t1 < 6.f) { r.Step(); }
	std::printf("  gate musket: %.2f s from nothing, %.2f s from stage %d after a swap, a save and a load\n", r.time - t1, rest, 4 - left);
	CHECK(r.time - t1 > rest + 0.7f);

	// R still talks and rests when there is something to do, even with an empty barrel.
	g.prog.quiver.undone[static_cast<int>(Weapon::GateMusket)] = 4;
	r.Teleport(r.world.FindThing("smith-oru")->pos + Vec3(130.f, 0.f, 20.f)); r.For(0.6f);
	CHECK(g.prompt.verb == Verb::Talk);
	r.Tap(Bind::Interact, 0.2f);
	CHECKM(std::count_if(r.said.begin(), r.said.end(), [](const Note& n) { return n.kind == NoteKind::Talk && n.a == "Smith Oru"; }) == 1 && h.act != Act::Reload, "act %d", static_cast<int>(h.act));
	// While she aims the same key loads.
	r.Key(Bind::Guard) = true; r.For(0.5f); r.Tap(Bind::Interact, 0.3f);
	CHECK(h.act == Act::Reload && std::count_if(r.said.begin(), r.said.end(), [](const Note& n) { return n.kind == NoteKind::Talk && n.a == "Smith Oru"; }) == 1);
}

void Loading()
{
	// R answers whatever stands near and only loads out of reach of it. The key of its own loads anywhere.
	const auto Beside = [](Bind b)
	{
		Street r;
		r.Own(Weapon::WatchCrossbow, 6);
		r.d.quiver->undone[static_cast<int>(Weapon::WatchCrossbow)] = static_cast<uint8_t>(GetRanged(Weapon::WatchCrossbow).stages);
		const Thing* t = r.world.FindThing("shrine-crownreach");
		r.Teleport(t->pos + YawDir(t->yaw) * 130.f, t->yaw + 180.f); r.For(0.4f); r.d.foes.clear();
		r.Tap(Bind::Ranged, 0.5f);
		CHECKM(r.d.hero.drawn && r.g.prompt.verb == Verb::Rest && r.d.WantsLoading(), "prompt %d", static_cast<int>(r.g.prompt.verb));
		r.Tap(b, 0.1f);
		return std::pair<bool, bool>(!r.g.atShrine.empty(), r.d.hero.act == Act::Reload);
	};
	CHECKM(Beside(Bind::Interact) == std::make_pair(true, false), "%s", "R at a shrine");
	CHECKM(Beside(Bind::Reload) == std::make_pair(false, true), "%s", "the reload key at a shrine");
}

void Won()
{
	// Without another ranged weapon the bow of the Mute Choir goes to the third slot. The game says which key draws it, and it works at once.
	Street r;
	Game& g = r.g;
	r.d.invincible = true;
	CHECK(g.prog.ranged == Weapon::Count && r.Beat(Boss::MuteChoir, 2));
	r.For(0.5f);
	CHECKM(g.prog.ranged == Weapon::HushBow && g.prog.slots[1] == Weapon::Count && r.Said(NoteKind::Hint, "Z draws it") == 1, "slot 2 %s, slot 3 %s", g.prog.slots[1] == Weapon::Count ? "empty" : "taken", g.prog.ranged == Weapon::HushBow ? "taken" : "empty");
	CHECKM(r.Of(Ammo::Arrow) == GetAmmo(Ammo::Arrow).training, "%d arrows to try it with", r.Of(Ammo::Arrow));
	r.count.clear();
	r.Tap(Bind::Ranged, 0.6f);
	CHECK(r.d.hero.drawn && r.d.hero.Current() == Weapon::HushBow);
	r.Key(Bind::Guard) = true; r.For(0.6f); r.Key(Bind::Light) = true; r.For(1.2f); r.Key(Bind::Light) = false; r.For(0.4f); r.Key(Bind::Guard) = false; r.For(0.6f);
	CHECKM(r.count[Ev::Loose] >= 1, "%s", "the bow of the Choir does not shoot");
	r.d.hero.charges = Tune().maxCharges;
	r.Tap(Bind::Awaken, 1.f);
	CHECKM(r.count[Ev::AwakenStart] == 1, "%s", "no awakening from the third slot");
}

void Buttons()
{
	Street r;
	Game& g = r.g;
	r.Range_();
	r.Own(Weapon::WatchCrossbow, 6);
	r.hands.gamepad = true;
	// Guard and the left stick draw the weapon. The guard button then already aims.
	r.Key(Bind::Guard) = true; r.For(0.2f); r.Tap(Bind::Sprint, 0.9f);
	CHECKM(r.d.hero.drawn && g.Aiming(), "act %d", static_cast<int>(r.d.hero.act));
	// Clicking the right stick changes sides instead of throwing a stone.
	const int stones = g.lures;
	r.Tap(Bind::Lock, 0.7f);
	CHECK(g.lures == stones && Dot(g.lens.eye - g.stride.pos, YawRight(g.lens.yaw)) < -35.f);
	r.Tap(Bind::Light, 0.4f);
	CHECK(r.count[Ev::Loose] == 1 && r.Of(Ammo::Bolt) == 5);
	// The interact button winds it and calls no horse.
	r.For(0.4f);
	r.Tap(Bind::Interact, 0.3f);
	CHECKM(r.d.hero.act == Act::Reload && !g.steed.Out(), "act %d", static_cast<int>(r.d.hero.act));
	r.For(3.f);
	CHECK(g.prog.quiver.undone[static_cast<int>(Weapon::WatchCrossbow)] == 0);
	// Aim assist slows the stick over somebody.
	const auto Stick = [&] { const float y0 = g.lens.yaw; r.hands.lookX = 0.4f; r.Step(); return Wrap180(g.lens.yaw - y0); };
	const float empty = Stick();
	const int id = r.Put(Foe::Bulwark, g.stride.pos + YawDir(g.lens.yaw) * 1200.f, 270.f);
	r.d.Find(id)->act = Act::Reel; r.d.Find(id)->hold = 60.f;
	r.See(r.d.Find(id)->pos + Vec3(0.f, 0.f, 110.f)); r.For(0.1f);
	const float over = Stick();
	CHECKM(r.d.foresight.foe == id && over < empty * 0.9f && over > empty * 0.5f, "%.2f over a foe, %.2f over nothing", over, empty);
}

void Saddle()
{
	Street r;
	Game& g = r.g;
	r.Range_();
	r.Own(Weapon::StreetShortbow, 12);
	r.Tap(Bind::Mount); r.For(4.f);
	for (int i = 0; i < 300 && !g.steed.Near(g.stride.pos); ++i) { r.Step(Norm(Flat(g.steed.pos - g.stride.pos))); }
	r.Tap(Bind::Mount, 1.f);
	CHECK(g.stride.Riding());
	// At a gallop east with the bow up, looking north. The horse goes on east.
	r.Key(Bind::Sprint) = true;
	for (int i = 0; i < 90; ++i) { r.Step(YawDir(g.stride.yaw)); }
	const float course = g.stride.yaw, pace = Len2D(g.stride.vel);
	r.Tap(Bind::Ranged, 0.f);
	r.Key(Bind::Guard) = true;
	for (int i = 0; i < 20; ++i) { r.hands.mouseX = -4.5f / (0.09f * r.prefs.Get(Opt::AimSpeed)); r.Step(YawDir(g.lens.yaw)); }
	for (int i = 0; i < 40; ++i) { r.Step(YawDir(g.lens.yaw)); }
	const float apart = std::fabs(Wrap180(g.lens.yaw - g.stride.yaw)), kept = std::fabs(Wrap180(g.stride.yaw - course));
	std::printf("  saddle: looking %.0f degrees off the course, which moved %.0f, at %.0f cm/s\n", apart, kept, Len2D(g.stride.vel));
	CHECK(g.Aiming() && apart > 40.f && kept < 25.f && Len2D(g.stride.vel) > pace * 0.7f);
	r.Key(Bind::Light) = true; for (int i = 0; i < 60; ++i) { r.Step(YawDir(g.lens.yaw)); }
	r.Key(Bind::Light) = false; r.Step(YawDir(g.lens.yaw)); r.Step(YawDir(g.lens.yaw));
	CHECK(r.count[Ev::Loose] == 1);
	// The carbine steadies while the horse is reined in, and no other way.
	r.Own(Weapon::RoadCarbine, 5); r.For(0.3f);
	const auto Gallop = [&](float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { r.Step(YawDir(g.stride.yaw)); } };
	r.Key(Bind::Guard) = false; if (!g.duel.hero.drawn) { r.Tap(Bind::Ranged, 0.f); }
	Gallop(1.5f); r.Key(Bind::Guard) = true; Gallop(1.f);
	const float wide = g.duel.hero.aim.spread;
	r.Key(Bind::Slide) = true; Gallop(0.4f);
	const float tight = g.duel.hero.aim.spread;
	CHECKM(g.Aiming() && g.stride.Riding() && g.stride.Braking() && tight < wide * 0.4f, "%.2f at a gallop, %.2f reined in", static_cast<double>(wide), static_cast<double>(tight));
}

// --- Who hands them out ----------------------------------------------------------------------------------------------
bool Reload(Street& r) { const std::string t = r.g.SaveText(); std::string e; const bool ok = r.g.LoadGame(t, "", e) && r.g.SaveText() == t; r.For(0.2f); return ok; }
void Give(Street& r, const char* giver, const char* quest) { CHECKM(r.Touch(giver, Verb::Talk), "cannot talk to %s", giver); CHECKM(r.g.quests.Active(quest) || r.g.quests.Done(quest), "%s did not start", quest); }
void Finished(Street& r, const char* quest) { for (int i = 0; i < 5; ++i) { r.Tick(); } CHECKM(r.g.quests.Done(quest), "%s is stuck on: %s", quest, r.g.quests.Line(quest).c_str()); }
/** Fetches something from the ground without looking for a fight first. The patrols beside it have calmed down by then. */
void Get(Street& r, const char* id) { r.Teleport(r.world.FindThing("shrine-crownreach")->pos + Vec3(200.f, 0.f, 0.f)); r.For(9.f); CHECKM(r.Touch(id, Verb::Use), "cannot take %s, prompt %s", id, r.g.prompt.text.c_str()); }
/** Everybody and everything of an errand can be walked to from the nearest shrine. */
void Reach(Street& r, const char* from, const char* to)
{
	std::vector<Vec3> way; Nav nav{r.world};
	const Thing* a = r.world.FindThing(from); const Thing* b = r.world.FindThing(to);
	CHECKM(a && b, "%s or %s is missing", from, to);
	if (a && b) { CHECKM(nav.Path(a->pos, b->pos, way, 220.f, 400000), "no way from %s to %s, stopped at %.0f %.0f", from, to, nav.best.x / kM, nav.best.y / kM); }
}

void Errands()
{
	Street r;
	Game& g = r.g;
	r.d.invincible = true;
	for (const char* to : {"quartermaster", "shepherd", "bolt-case-1", "bolt-case-2", "bolt-case-3", "lion-traveler"}) { Reach(r, "shrine-crownreach", to); }
	for (const char* to : {"bowyer", "yew-stave"}) { Reach(r, "shrine-cedar", to); }
	for (const char* to : {"gunsmith", "trial-powder"}) { Reach(r, "shrine-ash", to); }

	// The gate stores. Nothing is sold or given before the cases are back.
	const auto Stall = [&](const char* who) { g.atStall.clear(); r.Clear(60.f); r.Touch(who, Verb::Talk); r.Tick(); return g.atStall == who; };
	Give(r, "quartermaster", "short-by-three");
	CHECK(g.atStall.empty() && !g.prog.Owns(Weapon::WatchCrossbow));
	Get(r, "bolt-case-1"); Get(r, "bolt-case-2");
	CHECK(Reload(r) && !g.quests.Done("short-by-three"));
	Get(r, "bolt-case-3"); Finished(r, "short-by-three");
	CHECKM(g.prog.Owns(Weapon::WatchCrossbow) && g.prog.ranged == Weapon::WatchCrossbow && r.Of(Ammo::Bolt) == 6, "%d bolts", r.Of(Ammo::Bolt));
	CHECK(r.Said(NoteKind::Title, "Watch Crossbow is yours") == 1);
	CHECK(Stall("quartermaster"));

	// The shepherd's hounds are only there once she knows of them, and stay dead.
	const auto Hounds = [&] { int n = 0; for (const Fighter& f : r.d.foes) { n += f.kind == Foe::Hound && f.Alive() && Dist2D(f.pos, OnLand(132.f, -140.f)) < 3000.f ? 1 : 0; } return n; };
	r.Teleport(OnLand(120.f, -128.f)); r.For(1.f);
	CHECKM(Hounds() == 0, "%d hounds before anybody asked", Hounds());
	Give(r, "shepherd", "fold-hounds");
	r.Teleport(OnLand(120.f, -128.f)); r.For(1.f);
	CHECKM(Hounds() == 2, "%d hounds", Hounds());
	CHECK(r.Clear(200.f)); r.For(1.f); Finished(r, "fold-hounds");
	CHECK(g.prog.Owns(Weapon::ShepherdsSling) && r.Of(Ammo::Stone) == 20);
	CHECK(Reload(r));
	r.Teleport(OnLand(120.f, -128.f)); r.For(2.f);
	CHECKM(Hounds() == 0, "%d hounds came back", Hounds());

	// Cedar Vale: a longbow for a climb.
	Give(r, "bowyer", "yew-stave"); r.Clear(120.f); CHECK(r.Touch("yew-stave", Verb::Use)); Finished(r, "yew-stave");
	CHECK(g.prog.Owns(Weapon::YewLongbow) && r.Of(Ammo::Arrow) >= 12 && Stall("bowyer"));

	// The powder road: a rumour at the Lion Gate, a kettle on the Ash Steps, and two men with muskets.
	Give(r, "lion-traveler", "leaking-kettle");
	CHECK(!g.quests.Active("dry-powder"));
	r.Clear(120.f); CHECK(r.Touch("gunsmith", Verb::Talk)); Finished(r, "leaking-kettle");
	CHECKM(g.quests.Active("dry-powder"), "%s", "the gunsmith has work at once");
	CHECK(!g.prog.Owns(Weapon::RoadCarbine) && !Stall("gunsmith"));
	r.Teleport(OnLand(262.f, -1130.f)); r.For(1.f);
	int guns = 0; for (const Fighter& f : r.d.foes) { guns += f.kind == Foe::Musketeer && f.Alive() ? 1 : 0; }
	CHECKM(guns == 2, "%d musketeers", guns);
	CHECK(r.Clear(300.f)); r.For(1.f); Finished(r, "dry-powder");
	// The Road Carbine itself hangs under a cart in the Ochre Expanse, and test_south fetches it there. She pays in shot.
	CHECKM(!g.prog.Owns(Weapon::RoadCarbine) && r.Of(Ammo::Shot) == 10, "%d rounds", r.Of(Ammo::Shot));
	CHECK(Reload(r) && g.quests.Done("dry-powder") && r.Of(Ammo::Shot) == 10);

	// Her errand about the kites comes before the shop. It is played in test_homeb.
	r.Touch("gunsmith", Verb::Talk); r.Tick(); r.Touch("gunsmith", Verb::Talk); r.Tick();
	// What she sells: shot by the lot, and one Gate Musket. Prices are asked for what still fits.
	CHECK(Stall("gunsmith"));
	g.prog.wardrobe.silver = 5;
	CHECKM(!g.Buy(Ammo::Shot) && r.Of(Ammo::Shot) == 10 && g.prog.wardrobe.silver == 5, "%s", "no credit");
	r.d.quiver->Of(Ammo::Shot) = 3;
	g.prog.wardrobe.silver = 400;
	CHECK(g.Bundle(Ammo::Shot) == 4 && g.Price(Ammo::Shot) == 12 && g.Buy(Ammo::Shot) && r.Of(Ammo::Shot) == 7 && g.prog.wardrobe.silver == 388);
	r.d.quiver->Of(Ammo::Shot) = 9;
	CHECK(g.Bundle(Ammo::Shot) == 1 && g.Price(Ammo::Shot) == 3 && g.Buy(Ammo::Shot) && r.Of(Ammo::Shot) == 10 && !g.Buy(Ammo::Shot));
	CHECK(g.MusketForSale() && g.BuyMusket() && g.prog.Owns(Weapon::GateMusket) && g.prog.wardrobe.silver == 385 - Game::kMusketPrice && !g.MusketForSale() && !g.BuyMusket());
	g.atStall.clear();
	CHECK(!g.Buy(Ammo::Arrow));
	// Smiths and freed traders sell too, other people do not.
	// The first time the smith has something to say about nails, and after that he sells.
	CHECK(!Stall("smith-oru")); for (int k = 0; k < 4 && g.atStall.empty(); ++k) { r.Touch("smith-oru", Verb::Talk); r.Tick(); }
	CHECKM(g.atStall == "smith-oru" && g.quests.State("ten-nails"), "stall '%s', prompt '%s', nails %d", g.atStall.c_str(), g.prompt.text.c_str(), g.quests.State("ten-nails") != nullptr); CHECK(!Stall("asha"));
	// A shrine gives no shot.
	r.d.quiver->Of(Ammo::Shot) = 0; r.d.quiver->Of(Ammo::Bolt) = 0;
	r.Clear(60.f); CHECK(r.Touch("shrine-crownreach", Verb::Rest)); g.atShrine.clear();
	CHECKM(r.Of(Ammo::Shot) == 0 && r.Of(Ammo::Bolt) == 6, "%d and %d", r.Of(Ammo::Shot), r.Of(Ammo::Bolt));
}

void Wager()
{
	// Pell pays in steel. The race itself is run in test_story.
	Street r;
	r.g.quests.Start("roof-key");
	r.g.prog.quests["roof-key"].step = 1;
	r.Teleport(OnLand(-170.f, -20.f, 4.7f)); r.For(1.f);
	CHECKM(r.g.quests.Done("roof-key") && r.g.prog.Owns(Weapon::CourierKnives) && r.Of(Ammo::Knife) == 4, "%d knives", r.Of(Ammo::Knife));
}

void Powder()
{
	// Three waves that a blade hardly touches. The first victory brings the Rain Bell.
	const auto Blow = [](bool shot) {
		Street r;
		r.Own(Weapon::GateMusket, 10);
		r.Clear(60.f); r.Touch("trial-powder", Verb::Trial); r.For(1.6f);
		Fighter* f = nullptr;
		for (Fighter& q : r.d.foes) { if (q.Alive() && q.kind == Foe::Husk) { f = &q; break; } }
		if (!f || !r.g.trial.powder) { return -1.f; }
		f->hp = f->maxHp = 5000.f; const int id = f->id;
		r.d.invincible = true;
		if (shot) { r.Tap(Bind::Ranged, 0.4f); }
		for (float t = 0.f; t < 8.f; t += 1.f / 60.f)
		{
			f = r.d.Find(id);
			if (!f) { return -1.f; }
			f->act = Act::Reel; f->hold = 60.f;
			for (Fighter& q : r.d.foes) { if (q.id != id) { q.act = Act::Reel; q.hold = 60.f; } }
			if (shot) { r.Key(Bind::Guard) = true; r.See(f->pos + Vec3(0.f, 0.f, 100.f)); r.Key(Bind::Light) = t > 2.f && r.count[Ev::Report] == 0; r.Step(); }
			else { if (Dist2D(f->pos, r.g.stride.pos) > 200.f) { r.Warp(f->pos + Vec3(130.f, 0.f, 0.f), 180.f); } r.Key(Bind::Light) = std::fmod(t, 0.5f) < 0.1f; r.Step(); }
		}
		return 5000.f - r.d.Find(id)->hp;
	};
	const float ball = Blow(true), blade = Blow(false);
	std::printf("  powder trial: one ball %.0f, eight seconds of blade %.0f\n", ball, blade);
	CHECK(ball > 40.f && blade >= 0.f && blade < ball * 0.7f);

	Street r;
	Game& g = r.g;
	CHECK(r.Touch("trial-powder", Verb::Trial) && !g.trial.On() && r.Said(NoteKind::Denied, "Three Shots") == 1);
	r.Own(Weapon::StreetShortbow, 0);
	r.d.invincible = true;
	r.For(1.f); r.Clear(60.f);
	CHECK(r.Touch("trial-powder", Verb::Trial) && g.trial.On() && r.Of(Ammo::Arrow) == 10);
	int waves = 0, guns = 0;
	for (float t = 0.f; t < 40.f && g.trial.On(); t += 1.f)
	{
		r.For(1.f);
		int alive = 0; for (Fighter& f : r.d.foes) { if (f.Alive() && f.encounter == -10) { ++alive; guns += f.kind == Foe::Musketeer ? 1 : 0; f.hp = 0.f; f.act = Act::Dead; f.t = 0.f; } }
		waves += alive > 0 ? 1 : 0;
	}
	CHECK(r.Of(Ammo::Arrow) == 0);
	CHECKM(waves == 3 && guns == 2 && g.prog.Owns(Weapon::RainBell) && r.Of(Ammo::Shot) == 10 && !r.d.shotsOnly, "%d waves with %d muskets", waves, guns);
}

/** The ring lends rounds and takes back what is left, however the trial ends, and also in the save. */
void Lent()
{
	for (int way = 0; way < 3; ++way)
	{
		Street r; Game& g = r.g;
		r.Own(Weapon::RoadCarbine, 3); r.d.invincible = true;
		r.For(1.f); r.Clear(60.f);
		CHECK(r.Touch("trial-powder", Verb::Trial) && g.trial.On() && r.Of(Ammo::Shot) == 10);
		{ Progress p; SkillGraph graph; SkillBook book; std::string err; CHECK(graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), err)); book.Bind(&graph); CHECK(DecodeSave(g.SaveText(), p, book, err) && p.quiver.Of(Ammo::Shot) == 3 && r.Of(Ammo::Shot) == 10); }
		r.d.quiver->Of(Ammo::Shot) = way == 2 ? 2 : 6;
		if (way == 1) { r.d.invincible = false; g.duel.hero.hp = 1.f; Strike s; s.damage = 90.f; s.reach = 300.f; g.duel.Hit(s, g.stride.pos + Vec3(100.f, 0.f, 0.f), nullptr); r.For(6.f); }
		else { r.Teleport(OnLand(300.f, 100.f), 90.f); r.For(1.f); }
		CHECKM(!g.trial.On() && r.Of(Ammo::Shot) == (way == 2 ? 2 : 3), "way %d: %d rounds afterwards", way, r.Of(Ammo::Shot));
	}
	// A bow in one of the first two slots is as good as one in the third.
	Street r; r.g.prog.AwardBoss(Boss::MuteChoir); r.g.atShrine = "here"; CHECK(r.g.Equip(1, Weapon::HushBow)); r.g.atShrine.clear(); r.d.invincible = true;
	r.For(1.f); r.Clear(60.f); CHECK(r.g.prog.ranged == Weapon::Count && r.Touch("trial-powder", Verb::Trial) && r.g.trial.On());
}

/** What was earned before there was anything to earn waits at the next shrine, once. */
void Owed()
{
	Street r; Game& g = r.g;
	g.prog.quests["roof-key"].step = 1; g.prog.quests["roof-key"].done = true;
	g.prog.freed.insert("black-crucible"); g.prog.looted.insert("lion-gate"); g.prog.trials.insert("trial-powder");
	std::string err; CHECK(g.LoadGame(g.SaveText(), "", err)); r.For(1.f);
	CHECK(!g.prog.Owns(Weapon::CourierKnives) && !g.prog.Owns(Weapon::RoadCarbine));
	for (int i = 0; i < 2; ++i) { r.Clear(60.f); CHECK(r.Touch("shrine-crownreach", Verb::Rest)); r.For(0.5f); g.atShrine.clear(); }
	for (const Weapon w : {Weapon::CourierKnives, Weapon::RoadCarbine, Weapon::GateMusket, Weapon::RainBell}) { CHECKM(g.prog.Owns(w) && r.Said(NoteKind::Title, GetWeapon(w).name) == 1, "%s was announced %d times", GetWeapon(w).name, r.Said(NoteKind::Title, GetWeapon(w).name)); }
	for (const Weapon w : {Weapon::WatchCrossbow, Weapon::YewLongbow, Weapon::ShepherdsSling, Weapon::Minnow}) { CHECKM(!g.prog.Owns(w), "%s came for nothing", GetWeapon(w).name); }
}

/** One button on the pad does four things. What she needs most comes first. */
void Mercy()
{
	Street r; Game& g = r.g; r.Range_();
	r.Own(Weapon::ShepherdsSling, 20); r.hands.gamepad = true;
	r.Key(Bind::Guard) = true; r.For(0.2f); r.Tap(Bind::Sprint, 0.4f); r.Key(Bind::Guard) = false; r.For(0.6f);
	CHECK(g.duel.hero.drawn && !r.d.quiver->lure && g.prompt.verb == Verb::None);
	g.duel.hero.hp = 30.f; g.duel.hero.heals = 2;
	r.Tap(Bind::Interact, 2.f);
	CHECKM(g.duel.hero.heals == 1 && g.duel.hero.hp > 40.f && !r.d.quiver->lure, "%.0f health with a sling in her hand", static_cast<double>(g.duel.hero.hp));
	// The stone changes while she aims.
	r.Key(Bind::Guard) = true; r.For(0.5f); r.Tap(Bind::Interact, 0.2f); r.Key(Bind::Guard) = false; r.For(0.6f); CHECK(r.d.quiver->lure);
	// A back that has not turned round goes before everything else.
	const int id = r.Put(Foe::Watchman, g.stride.pos + YawDir(g.stride.yaw) * 150.f, g.stride.yaw);
	Fighter* f = r.d.Find(id); f->beat = {f->pos}; f->faces = f->yaw; f->encounter = 900;
	r.For(0.1f); CHECK(g.mark.way != Way::None);
	r.Tap(Bind::Interact, 3.f); CHECKM(r.count[Ev::Slay] == 1, "%d takedowns", r.count[Ev::Slay]);
	// An empty gun is loaded once there is nothing left to heal.
	r.d.ClearFoes(); r.Own(Weapon::GateMusket, 5); r.d.quiver->undone[static_cast<int>(Weapon::GateMusket)] = 4;
	r.Key(Bind::Guard) = true; r.For(0.2f); r.Tap(Bind::Sprint, 0.4f); r.Key(Bind::Guard) = false; r.For(0.6f);
	g.duel.hero.hp = 30.f; g.duel.hero.heals = 1; r.Tap(Bind::Interact, 2.f);
	CHECK(g.duel.hero.heals == 0 && r.d.quiver->undone[static_cast<int>(Weapon::GateMusket)] == 4);
	r.Tap(Bind::Interact, 4.f); CHECKM(r.d.quiver->undone[static_cast<int>(Weapon::GateMusket)] == 0, "%d stages left", static_cast<int>(r.d.quiver->undone[static_cast<int>(Weapon::GateMusket)]));
}

// --- Soldiers with muskets -------------------------------------------------------------------------------------------
size_t Camp_(const World& w, const char* id) { for (size_t i = 0; i < w.outposts.size(); ++i) { if (w.outposts[i].id == id) { return i; } } return 0; }

void Garrisons()
{
	World w;
	w.Build();
	int camps = 0, men = 0, towers = 0, patrols = 0, runners = 0;
	for (const Outpost& o : w.outposts)
	{
		int here = 0;
		for (const Guard& g : o.guards)
		{
			CHECKM((g.role == Role::Musket) == (g.foe == Foe::Musketeer), "%s", o.id.c_str());
			runners += g.role == Role::Runner ? 1 : 0;
			if (g.role == Role::Musket) { ++here; towers += g.post.z > OnLand(g.post.x / kM, g.post.y / kM).z + 300.f ? 1 : 0; }
		}
		camps += here > 0 ? 1 : 0; men += here;
	}
	for (const Encounter& e : w.encounters) { patrols += std::count(e.foes.begin(), e.foes.end(), Foe::Musketeer) > 0 ? 1 : 0; }
	std::printf("  %d musketeers in %d of %zu garrisons, %d of them on towers, and in %d encounters\n", men, camps, w.outposts.size(), towers, patrols);
	CHECK(camps >= 6 && camps <= 9 && men >= 10 && towers >= 3 && patrols == 4 && runners >= 24);
}

void Alarm()
{
	// Behind the Lion Gate, out of sight. A musket sends somebody to the bell. A bow does not, and neither does waiting.
	int came = 0;
	const auto Toll = [&came](Weapon arm, bool cut) {
		Street r;
		const size_t i = Camp_(r.world, "lion-gate");
		const Outpost& o = r.world.outposts[i];
		if (arm != Weapon::Count) { r.Own(arm, 10); }
		r.d.invincible = true;
		// Out of everybody's sight, high above the road and to one side. The camp hears what happens there.
		const Vec3 spot = o.pos + YawDir(o.standYaw + 180.f) * (o.radius * 0.5f + 3200.f) + Vec3(0.f, 0.f, 1500.f);
		const auto Hold = [&](float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { r.g.stride.pos = spot; r.g.stride.vel = {}; r.walk.s = r.g.stride; r.Step(); } };
		Hold(1.f);
		if (cut) { r.g.posts[i].cut = true; }
		if (arm != Weapon::Count)
		{
			r.Key(Bind::Ranged) = true; Hold(0.05f); r.Key(Bind::Ranged) = false; Hold(0.6f);
			r.Key(Bind::Guard) = true; Hold(1.4f); r.Key(Bind::Light) = true; Hold(1.1f); r.Key(Bind::Light) = false; Hold(0.2f); r.Key(Bind::Guard) = false;
			CHECKM(r.count[Ev::Loose] == 1, "%s was fired %d times", GetWeapon(arm).name, r.count[Ev::Loose]);
		}
		float rang = -1.f;
		int saw = 0; came = 0;
		for (float t = 0.f; t < 40.f; t += 0.5f)
		{
			Hold(0.5f);
			const Post* p = r.g.PostOf(o);
			for (const Fighter& f : r.d.foes) { saw += rang < 0.f && f.encounter == kCamps + static_cast<int>(i) && f.aware ? 1 : 0; }
			int now = 0; for (const Fighter& f : r.d.foes) { now += f.encounter == kCamps + static_cast<int>(i) && f.Alive() && f.mind != Mind::Calm ? 1 : 0; }
			came = std::max(came, now);
			if (p && p->rang && rang < 0.f) { rang = t; }
		}
		if (!cut) { CHECKM(saw == 0, "%d saw her before the bell rang", saw); }
		return rang;
	};
	const float shot = Toll(Weapon::GateMusket, false), bow = Toll(Weapon::StreetShortbow, false), calm = Toll(Weapon::Count, false);
	const int still = came;
	// With the rope cut there is no bell to run to, but ears still work.
	const float dumb = Toll(Weapon::GateMusket, true);
	std::printf("  with the rope cut nobody rings (%.0f), and %d leave their round to look. In silence %d do\n", dumb, came, still);
	CHECK(dumb < 0.f && came >= 3 && still == 0);
	std::printf("  Lion Gate: the bell rings %.0f s after a musket, bow %.0f, silence %.0f\n", shot, bow, calm);
	CHECK(shot > 3.f && shot < 40.f && bow < 0.f && calm < 0.f);
}

void Volley()
{
	// A gate guard with a musket, on the ground of the Black Crucible. He can be seen taking aim; whoever steps aside is not hit.
	const auto Stand = [](bool move, bool rush) {
		Street r;
		const size_t i = Camp_(r.world, "black-crucible");
		const Outpost& o = r.world.outposts[i];
		r.Warp(o.pos + Vec3(0.f, 0.f, 0.f), 0.f); r.For(0.6f);
		Fighter* m = nullptr;
		for (Fighter& f : r.d.foes) { if (f.role == Role::Musket && f.pos.z < OnLand(f.pos.x / kM, f.pos.y / kM).z + 300.f) { m = &f; break; } }
		CHECKM(m != nullptr, "%s", "nobody with a musket stands on the ground");
		struct Out { int shots = 0; float hurt = 0.f, warn = 0.f; int loads = 0; bool broke = false; } out;
		if (!m) { return out; }
		const int id = m->id;
		// Only the two of them.
		r.d.foes.erase(std::remove_if(r.d.foes.begin(), r.d.foes.end(), [id](const Fighter& f) { return f.id != id; }), r.d.foes.end());
		m = r.d.Find(id); m->aware = true; m->maxHp = m->hp = 4000.f;
		for (float turn = 0.f; turn < 360.f; turn += 20.f)
		{
			// Closer than ten meters the ball is there before he has left its way, so he stands at twelve.
			const Vec3 to = m->pos + YawDir(m->yaw + turn) * 1200.f;
			const float z = r.world.Ground(to + Vec3(0.f, 0.f, 200.f), 400.f);
			if (z < -1e8f || !r.world.Free({to.x, to.y, z + 20.f}, 40.f, 160.f)) { continue; }
			r.Warp(to, m->yaw + turn + 180.f);
			if (LockOn::Visible(*m, r.g.stride.pos + Vec3(0.f, 0.f, 120.f), r.world)) { break; }
		}
		r.d.hero.hp = 100.f; const float hp = 100.f;
		float aimed = 0.f;
		for (float t = 0.f; t < 16.f && out.shots < 1; t += 1.f / 60.f)
		{
			Fighter* f = r.d.Find(id);
			const Vec3 to = Norm(Flat(f->pos - r.g.stride.pos));
			if (f->act == Act::Attack && f->mv && f->mv->clip == Clip::Musket) { aimed += 1.f / 60.f; }
			r.Step(move && aimed > 0.9f ? YawRight(DirYaw(to)) : Vec3());
			for (const Event& e : r.log) { if (e.type == Ev::Report && e.b == 0) { ++out.shots; } }
			r.log.clear();
		}
		out.warn = aimed;
		for (int k = 0; k < 40; ++k) { r.Step(move ? YawRight(DirYaw(Flat(r.d.Find(id)->pos - r.g.stride.pos))) : Vec3()); }
		out.hurt = hp - r.d.hero.hp;
		// He loads now. A blow stops that and hurts more.
		for (float t = 0.f; t < 3.f && r.d.Find(id)->act != Act::Reload; t += 1.f / 60.f) { r.Step(); }
		out.loads = r.d.Find(id)->act == Act::Reload ? 1 : 0;
		if (rush && out.loads)
		{
			r.d.hero.act = Act::Free;
			r.Warp(r.d.Find(id)->pos + YawDir(r.d.Find(id)->yaw + 180.f) * 110.f, r.d.Find(id)->yaw);
			r.Tap(Bind::Heavy, 0.9f);
			const Fighter* f = r.d.Find(id);
			out.broke = f->hp < 4000.f && f->spent && f->act != Act::Reload;
		}
		return out;
	};
	const auto still = Stand(false, true), aside = Stand(true, false);
	std::printf("  black crucible: %.2f s of aiming, %.0f damage to whoever stands still, %.0f to whoever steps aside\n", still.warn, still.hurt, aside.hurt);
	CHECK(still.shots == 1 && still.warn > 1.f && still.hurt > 15.f && still.loads == 1);
	CHECKM(still.broke, "%s", "a blow interrupts the reload");
	CHECK(aside.shots == 1 && aside.hurt <= 0.f);
}

void Armories()
{
	// The matchlock of the Black Crucible is there for a thief and for whoever takes the place, once.
	for (const bool rob : {true, false})
	{
		Street r;
		Game& g = r.g;
		const size_t i = Camp_(r.world, "black-crucible");
		const Outpost& o = r.world.outposts[i];
		r.d.invincible = true;
		const auto Down = [&] { for (Fighter& f : r.d.foes) { if (f.encounter == kCamps + static_cast<int>(i)) { f.hp = 0.f; f.act = Act::Dead; f.t = 0.f; } } };
		const auto Box = [&] { r.Warp(o.chest, o.chestYaw + 180.f); r.For(0.4f); g.prog.keys.insert(o.id); r.Press(Verb::Key); r.For(0.2f); return r.Press(Verb::Open); };
		const auto Take = [&] { Down(); r.For(9.f); return g.prog.freed.count(o.id) == 1; };
		if (rob) { r.Own(Weapon::StreetShortbow, 0); }
		r.Warp(o.chest, o.chestYaw + 180.f); r.For(0.4f);
		if (rob)
		{
			for (Fighter& f : r.d.foes) { if (f.encounter == kCamps + static_cast<int>(i)) { f.act = Act::Dormant; } }
			CHECKM(Box(), "strongbox: %s", g.prompt.text.c_str());
		}
		else { CHECK(Take()); }
		r.For(0.3f);
		CHECKM(g.prog.Owns(Weapon::RoadCarbine) && r.Of(Ammo::Shot) == 10, "%s: %d rounds", rob ? "robbed" : "freed", r.Of(Ammo::Shot));
		if (rob) { CHECKM(r.Of(Ammo::Arrow) == GetAmmo(Ammo::Arrow).lot * 2 && r.Of(Ammo::Knife) == 0, "%d arrows and %d knives for somebody with a bow", r.Of(Ammo::Arrow), r.Of(Ammo::Knife)); }
		r.d.quiver->Of(Ammo::Shot) = 0;
		if (rob) { CHECK(Take()); } else { CHECK(Box()); }
		r.For(0.3f);
		// The musket and its rounds come once. The chest beside the strongbox holds two lots for whoever can already fire them.
		const int chest = rob ? 0 : GetAmmo(Ammo::Shot).lot * 2;
		CHECKM(r.Of(Ammo::Shot) == chest && r.Said(NoteKind::Title, "Road Carbine is yours") == 1, "%d rounds the second time", r.Of(Ammo::Shot));
	}
}
} // namespace

int main(int argc, char** argv)
{
	const char* part = argc > 1 ? argv[1] : "";
	const auto On = [part](const char* n) { return !*part || !std::strcmp(part, n); };
	if (On("hands")) { Keys(); Hit(); Load(); Loading(); Won(); Buttons(); Mercy(); Saddle(); }
	if (On("ways")) { Errands(); Wager(); Powder(); Lent(); Owed(); }
	if (On("posts")) { Garrisons(); Alarm(); Volley(); Armories(); }
	return Done("marks");
}
