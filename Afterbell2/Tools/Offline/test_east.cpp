// The Basalt March and Stillwater Reach as they are played: every quest from its giver to what it leaves behind, both ways of both choices, and lost and taken up again in the middle.
// parts: goods pay shafts shift name tell call coin shoe rafts sources-basalt sources-lake
#include "chapter.h"
#include <cstring>

using namespace ab;

namespace
{
constexpr Region kMarch = Region::BasaltMarch, kReach = Region::StillwaterReach;

struct East : Chapter
{
	Vec3 Of(const char* id) const { const Thing* t = world.FindThing(id); return t ? t->pos : Vec3(); }
	/** Beaten, and up again at the last fire. */
	bool Fall()
	{
		d.invincible = false; d.hero.hp = 0.f; d.hero.act = Act::Dead; d.hero.t = 0.f; d.events.push_back({Ev::HeroDown, g.stride.pos, {}, 0, 0, 0.f, "fall"});
		for (int i = 0; i < 600 && g.phase == Phase::Play; ++i) { Tick(); }
		const bool fell = g.phase == Phase::Dead;
		for (int i = 0; i < 900 && g.phase == Phase::Dead; ++i) { Tick(); }
		d.invincible = true; Run(0.3f);
		return fell && g.phase == Phase::Play;
	}
	/** Lost, saved and loaded where he is now: the same step of the same quest, with as much of it done as before. */
	void Lost(const char* quest, int kept)
	{
		const std::string at = At(quest);
		CHECKM(Fall(), "%s, %s: he does not get up again", quest, at.c_str());
		CHECKM(At(quest) == at && Got(quest) == kept, "%s: beaten at %s with %d done, he finds %s with %d", quest, at.c_str(), kept, At(quest).c_str(), Got(quest));
		CHECKM(Reload() && At(quest) == at && Got(quest) == kept, "%s, %s: a reload finds %s with %d", quest, at.c_str(), At(quest).c_str(), Got(quest));
	}
	/** Hears it from the giver and says yes, as a player does. */
	bool Asked(const char* quest, const char* giver)
	{
		for (int k = 0; k < 6 && !g.quests.State(quest); ++k) { Touch(giver, Verb::Talk); Run(0.2f); }
		return g.quests.Active(quest);
	}
	/** Everything somebody has to say, once round. */
	bool Speaks(const char* who, const char* of) { for (int k = 0; k < 7; ++k) { if (Says(who).find(of) != std::string::npos) { return true; } } std::printf("  %s does not say '%s' but '%s'\n", who, of, Says(who).c_str()); return false; }
	int Goods(const char* stall) { int n = 0; for (const StallGood& s : g.quests.goods) { n += s.stall == stall && g.quests.Holds(s.when) ? 1 : 0; } return n; }
	/** What a stall asks for all it has, for comparing two sides of a choice. */
	int Asks(const char* stall) { int n = 0; for (const StallGood& s : g.quests.goods) { n += s.stall == stall && g.quests.Holds(s.when) ? s.price : 0; } return n; }
	bool Near_(const char* who, float x, float y, float within = 300.f) { const int i = world.ThingIndex(who); return i >= 0 && Dist2D(g.ThingPos(static_cast<size_t>(i)), Vec3(x, y, 0.f) * kM) < within; }
	/** Through a way in the rock. True when he comes out near the other end. */
	bool Through(const char* from, const char* to)
	{
		if (!Touch(from, Verb::Use)) { return false; }
		Run(0.6f);
		return Dist2D(g.stride.pos, Of(to)) < 600.f && g.stride.grounded;
	}
	/** Rides a car from one end of its rope to the other. */
	bool Ride(const char* lift, int from)
	{
		const Carrier* c = nullptr; for (const Carrier& k : world.carriers) { if (k.id == lift) { c = &k; } }
		if (!c) { return false; }
		const Vec3 a = c->path[static_cast<size_t>(from)], b = c->path[static_cast<size_t>(1 - from)];
		// Only one car, and it is at the other end: it has to be called.
		const auto Here = [&] { for (const Game::Car& k : g.cars) { if (&world.carriers[static_cast<size_t>(k.carrier)] == c && Dist(k.pos, a) < 60.f) { return true; } } return false; };
		if (!Here()) { if (!Press(Verb::Use)) { std::printf("  %s cannot be called: '%s'\n", lift, g.prompt.text.c_str()); return false; } for (int i = 0; i < 60 * 40 && !Here(); ++i) { Tick(); } }
		for (int i = 0; i < 60 * 40 && g.Aboard() < 0; ++i) { Pad p; const Vec3 off = Flat(a - g.stride.pos); p.move = Norm(off) * (Len(off) > 260.f ? 1.f : 0.45f); Tick(p); if (Len(off) < 60.f) { break; } }
		Run(0.3f);
		if (g.Aboard() < 0) { std::printf("  not aboard %s: %.1f %.1f %.1f\n", lift, g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100); return false; }
		if (!Press(Verb::Use)) { std::printf("  no brake on %s: '%s'\n", lift, g.prompt.text.c_str()); return false; }
		for (int i = 0; i < 60 * 40 && std::fabs(g.stride.pos.z - b.z) > 40.f; ++i) { Tick(); }
		Run(0.5f);
		return std::fabs(g.stride.pos.z - b.z) < 60.f;
	}
};

/** The deed of the march as far as the timber, with every way there is of losing it on the way. */
void Quarry(East& r, bool slowly)
{
	Game& g = r.g;
	r.Fresh(r.Of("basalt-foreman") + Vec3(0.f, 300.f, 0.f));
	CHECK(r.Asked("two-hands", "basalt-foreman") && r.At("two-hands") == "props" && r.Speaks("basalt-foreman", "Lowest first"));
	if (slowly)
	{
		CHECK(!g.quests.Holds("done:two-hands") && !r.g.prog.Has(Element::Stone)); r.said.clear();
		CHECK(!r.Touch("source-stone", Verb::Wake) && !r.Touch("gallery-pit", Verb::Use) && !r.Touch("tunnel-east", Verb::Use) && r.On(LayerOf(kMarch, 0)) && !r.On(LayerOf(kMarch, 4)));
		// The wrong order undoes itself.
		CHECK(r.Touch("prop-low", Verb::Use) && r.Got("two-hands") == 1 && r.Touch("prop-high", Verb::Use) && r.Got("two-hands") == 0 && r.Told("Lowest first"));
		CHECK(r.Touch("prop-low", Verb::Use) && r.Touch("prop-mid", Verb::Use) && r.Got("two-hands") == 2);
		r.Lost("two-hands", 2);
	}
	CHECK(r.Step("two-hands") && r.At("two-hands") == "rope");
	if (slowly)
	{
		// With the rope in both hands, down the rim lift, past the bell and along the ledge to the winch. On foot, all of it.
		CHECK(r.Touch("lift-coil", Verb::Lift) && g.quests.hands == "lift-coil"); r.Lost("two-hands", 0); CHECK(g.quests.hands.empty());
		CHECK(r.Touch("lift-coil", Verb::Lift));
		CHECKM(r.Walk(Vec3(-972.f, 4434.f, World::Height(-972.f * kM, 4434.f * kM) / kM) * kM, 60.f, 200.f), "%s", "no way from the rack to the lift");
		CHECK(r.Ride("lift-rim", 0) && g.quests.hands == "lift-coil");
		CHECKM(r.Go(r.Of("lift-winch"), 60.f, [&] { return g.prompt.verb == Verb::Place; }) && g.quests.hands == "lift-coil", "from the lift to the winch he comes as far as %.1f %.1f %.1f", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100);
		CHECK(r.Press(Verb::Place)); r.Run(0.3f);
	}
	else { CHECK(r.Step("two-hands")); }
	CHECK(r.At("two-hands") == "hold");
	if (slowly)
	{
		r.Near(r.g.quests.Current("two-hands")->at, 300.f); r.Stand(r.g.quests.Current("two-hands")->at, 90.f, [&] { return r.Got("two-hands") == 1; });
		CHECK(r.Got("two-hands") == 1); r.Run(4.f); r.Lost("two-hands", 1);
	}
	CHECK(r.Step("two-hands") && r.At("two-hands") == "timber");
}
void Timber(East& r, int side)
{
	Game& g = r.g;
	r.sides["last-timber"] = side;
	const char* mine = side ? "tunnel-pit" : "gallery-pit", * far_ = side ? "tunnel-east" : "gallery-rim", * lost = side ? "gallery-pit" : "tunnel-pit";
	Quarry(r, side == 0);
	const std::string before = r.Says("caravan-lead"), clerk = r.Says("pay-clerk");
	CHECKM(before.find("mules") != std::string::npos || before.find("bales") != std::string::npos, "%s", before.c_str()); CHECK(!clerk.empty());
	// Both stand at their own hole, and each of them speaks for the other as well.
	CHECK(r.Touch("last-timber", Verb::Lift)); r.Lost("two-hands", 0);
	// Asked back once, and a no is a no.
	CHECK(r.Touch("last-timber", Verb::Lift)); r.Near(r.Of(mine), 180.f); CHECK(r.Press(Verb::Decide) || r.Touch(mine, Verb::Decide)); CHECK(!g.asking.choice.empty()); g.Answer(false); r.Run(0.3f);
	CHECK(r.At("two-hands") == "timber" && g.quests.Chosen("last-timber").empty());
	CHECK(r.Step("two-hands") && g.quests.Chosen("last-timber") == (side ? "pay" : "goods") && r.At("two-hands") == "slate");
	CHECK(r.Reload() && r.Fall() && g.quests.Chosen("last-timber") == (side ? "pay" : "goods"));
	// Slate: stand still, look at something else, and do not run at him.
	CHECK(!g.prog.Has(Mount::Slate));
	r.Near(r.Of("source-stone"), 260.f);
	for (int i = 0; i < 60 * 120 && r.At("two-hands") == "slate"; ++i) { Pad p; r.Tick(p); if (g.prompt.verb == Verb::Greet) { p.interact = true; r.Tick(p); } }
	CHECKM(g.quests.Done("two-hands") && g.prog.Has(Mount::Slate), "Slate: %s", r.At("two-hands").c_str());
	CHECK(r.Reload());

	// What stays: the lift, one way through the hill, one heap of stone, and everybody's word on it.
	CHECK(r.On(LayerOf(kMarch, 4)) && !r.On(LayerOf(kMarch, 0)) && r.On(LayerOf(kMarch, 5)) == (side == 0) && r.On(LayerOf(kMarch, 6)) == (side == 1));
	CHECK(r.Through(mine, far_) && r.Through(far_, mine) && !r.Through(lost, far_));
	CHECK(r.Touch("source-stone", Verb::Wake)); r.Run(0.5f); CHECKM(g.prog.Has(Element::Stone), "%s", "the stone in the frame stays shut");
	CHECK(g.quests.Quiet("basalt-bench"));
	CHECK(r.Speaks("basalt-foreman", side ? "Forty paid" : "slices") && r.Speaks("rope-hand", "never cut") && r.Speaks("caravan-lead", side ? "Eleven families" : "Every bale") && r.Speaks("pay-clerk", side ? "by noon" : "eleven metres"));
	CHECKM(r.Goods(side ? "pay-clerk" : "caravan-lead") == 2 && r.Goods(side ? "caravan-lead" : "pay-clerk") == 0 && r.Asks(side ? "pay-clerk" : "caravan-lead") == 23, "%d goods for %d", r.Goods(side ? "pay-clerk" : "caravan-lead"), r.Asks(side ? "pay-clerk" : "caravan-lead"));
	CHECK(!r.Near_("caravan-lead", -1004.4f, 4618.f) && !r.Near_("pay-clerk", -1037.4f, 4618.f));
	// The goods lift, up and down.
	const Carrier* lift = nullptr; for (const Carrier& c : r.world.carriers) { if (c.id == "lift-goods") { lift = &c; } }
	CHECK(lift); if (!lift) { return; }
	// The car is open to the ledge and to the floor of the shaft.
	r.Teleport(lift->path[1] + Vec3(0.f, 450.f, 0.f)); r.Run(0.3f); CHECK(r.Ride("lift-goods", 1));
	const Vec3 lip = lift->path[0] + Vec3(0.f, -900.f, 0.f); CHECKM(r.Go(lip, 12.f, [&] { return Dist2D(g.stride.pos, lip) < 120.f; }) && g.stride.pos.z > lip.z - 60.f, "from the car to the ledge: %.1f %.1f %.1f", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100); CHECK(r.Ride("lift-goods", 0));
}
void Goods(East& r) { Timber(r, 0); }
void Pay(East& r) { Timber(r, 1); }

/** From the foot of the second shaft to all three ledges, with his hands and feet. */
void Shafts(East& r)
{
	Game& g = r.g;
	r.Fresh(OnLand(-968.f, 4589.f)); r.Begin("two-hands");
	const auto Up = [&](const char* id, float seconds)
	{
		// To the foot of the stone that leans against the wall, up over it, and across to the prop.
		const Vec3 to = r.Of(id); float stuck = 0.f; int side = 1;
		r.Go(Vec3(-992.f * kM, to.y + 1900.f, 0.f), 20.f); r.Go(Vec3(-992.f * kM, to.y + 1500.f, 0.f), 4.f);
		for (float t = 0.f; t < seconds; t += 1.f / 60.f)
		{
			if (Dist2D(g.stride.pos, to) < 170.f && std::fabs(g.stride.pos.z - to.z) < 180.f && g.stride.gait == Gait::Ground) { return true; }
			const bool low = g.stride.pos.z < to.z - 150.f;
			Pad p; const Vec3 way = low ? Norm(Vec3(-992.f * kM - g.stride.pos.x, -900.f, 0.f)) : Norm(Flat(to - g.stride.pos)); p.move = way; p.jumpHeld = true; p.jump = low && g.stride.gait == Gait::Ground;
			if (g.stride.gait == Gait::Climb || g.stride.gait == Gait::Ledge) { p.move = -g.stride.wall; p.sprint = false; }
			stuck = Len(g.stride.vel) < 60.f ? stuck + 1.f / 60.f : 0.f;
			if (stuck > 0.4f) { p.jump = true; p.move = Norm(way + YawRight(DirYaw(way)) * (0.8f * static_cast<float>(side))); if (stuck > 0.9f) { side = -side; stuck = 0.f; } }
			r.Tick(p);
		}
		std::printf("  to %s he comes as far as %.1f %.1f %.1f (it is at %.1f %.1f %.1f), %s\n", id, g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100, to.x / 100, to.y / 100, to.z / 100, GaitName(g.stride.gait));
		return false;
	};
	float t0 = r.time;
	for (const char* id : {"prop-low", "prop-mid", "prop-high"}) { CHECKM(Up(id, 90.f), "no way up to %s", id); CHECKM(r.Press(Verb::Use), "%s cannot be turned from where he comes up: '%s'", id, g.prompt.text.c_str()); r.Run(0.4f); }
	CHECKM(r.At("two-hands") == "rope", "after three props he is at %s with %d", r.At("two-hands").c_str(), r.Got("two-hands"));
	std::printf("  three ledges take %.0f s\n", r.time - t0);
}

/** The Last Shift. */
void Shift(East& r)
{
	Game& g = r.g;
	r.Fresh(r.Of("old-liftmaster") + Vec3(200.f, 0.f, 0.f));
	CHECK(r.Asked("last-shift", "old-liftmaster") && !g.prog.Owns(Weapon::Liftmaster));
	CHECK(r.Shown("flat-hat")); r.Lost("last-shift", 0);
	// Out along the arm: he stands on it, over the drop.
	CHECK(r.Touch("flat-hat", Verb::Use)); r.Run(0.3f); CHECK(r.At("last-shift") == "give");
	CHECK(r.Reload() && r.Step("last-shift") && r.At("last-shift") == "dark");
	// Sitting down, called away, and sitting down again.
	CHECK(r.Speaks("old-liftmaster", "dark, not dim")); r.Lost("last-shift", 0);
	CHECK(r.Step("last-shift") && r.At("last-shift") == "ring" && r.g.quests.Holds("night"));
	CHECK(r.Touch("shift-rim", Verb::Use) && r.Got("last-shift") == 1 && r.Touch("shift-floor", Verb::Use) && r.Got("last-shift") == 0 && r.Told("Rim, ledge, floor"));
	CHECK(r.Touch("shift-rim", Verb::Use) && r.Touch("shift-ledge", Verb::Use)); r.Lost("last-shift", 2);
	CHECK(r.Touch("shift-floor", Verb::Use) && r.At("last-shift") == "tell");
	CHECK(r.Says("old-liftmaster").find("Nineteen men") != std::string::npos && r.Reload() && r.Play("last-shift"));
	CHECK(g.prog.Owns(Weapon::Liftmaster));
	CHECK(r.Reload() && g.prog.Owns(Weapon::Liftmaster));
}

/** The Newest Name, played before anything else is decided. */
void Name(East& r)
{
	Game& g = r.g;
	r.Fresh(r.Of("letter-cutter") + Vec3(200.f, 0.f, 0.f));
	CHECK(r.Asked("newest-name", "letter-cutter") && r.Step("newest-name") && r.At("newest-name") == "chalk");
	CHECK(r.Touch("chalk-1", Verb::Use) && r.Touch("chalk-2", Verb::Use)); r.Lost("newest-name", 2);
	CHECK(r.Out("letter-hounds") == 0 && r.Step("newest-name") && r.At("newest-name") == "walk");
	const auto Her = [&] { return g.ThingPos(static_cast<size_t>(r.world.ThingIndex("name-girl"))); };
	const auto Along = [&] { const QuestSave* s = g.quests.State("newest-name"); return s ? s->along : -1; };
	r.Near(Her(), 300.f); CHECK(r.Beside(Her, 90.f, [&] { return Along() >= 2; })); { const int n = Along(); CHECK(r.Fall() && Along() == n && r.Reload() && Along() == n && r.At("newest-name") == "walk"); }
	CHECK(r.Step("newest-name") && r.At("newest-name") == "line" && r.Near_("name-girl", -766.f, 5054.f, 500.f));
	CHECK(!r.On(LayerOf(kMarch, 7)) && r.Step("newest-name") && g.quests.Done("newest-name") && r.On(LayerOf(kMarch, 7)));
	CHECK(r.Reload() && r.On(LayerOf(kMarch, 7)) && !r.Says("letter-cutter").empty() && !r.Says("name-girl").empty());
}

/** The main line has brought him to the archive. */
void Far(East& r)
{
	Game& g = r.g;
	for (const Boss b : {Boss::Bellkeeper, Boss::GateSculptor, Boss::Archivist, Boss::KeeperOfFares}) { g.prog.AwardBoss(b); }
	g.quests.Learn("crossed");
	QuestSave& s = g.prog.quests["last-ferry"]; s.at = "clerks"; s.step = g.quests.StepOf(*g.quests.Def("last-ferry"), "clerks");
	std::string error; CHECK(g.LoadGame(g.SaveText(), "", error)); r.d.invincible = true; r.Run(0.5f);
	CHECK(r.At("last-ferry") == "archive");
}
/** The deed of the reach, from before he has read anything. */
void Queue(East& r, int side)
{
	Game& g = r.g;
	r.sides["queue"] = side;
	r.Fresh(r.Of("copyist") + Vec3(200.f, 0.f, 0.f));
	CHECK(r.Shown("queue-first") && r.Shown("queue-caller") && r.On(LayerOf(kReach, 0)) && !r.On(LayerOf(kReach, 4)) && !r.On(LayerOf(kReach, 5)));
	// It begins with the page. The main line shows him where that is, and she has nothing to ask of somebody who has not read it.
	CHECK(!r.Asked("who-paid", "copyist"));
	Far(r); CHECK(r.Speaks("copyist", "Year, then shore, then hour")); mainline::Archive(r);
	CHECK(r.Touch("note-manifest", Verb::Read)); r.Run(0.3f); r.Press(Verb::Read); r.Run(0.2f); r.Press(Verb::Read); r.Run(0.3f);
	CHECK(r.Asked("who-paid", "copyist") && r.At("who-paid") == "caller" && r.Speaks("copyist", "Ysolde"));
	if (side == 0) { r.Lost("who-paid", 0); }
	CHECK(r.Says("queue-caller").find("something") != std::string::npos && r.Reload() && r.Step("who-paid") && r.At("who-paid") == "key");
	// Through the water with it, and a rest on the bank.
	CHECK(r.Touch("clock-key", Verb::Lift) && g.quests.hands == "clock-key");
	if (side == 0) { r.Lost("who-paid", 0); CHECK(r.Touch("clock-key", Verb::Lift)); }
	r.Go(Vec3(226.f, 5434.f, 0.f) * kM, 10.f); CHECKM(r.Go(Vec3(212.f, 5434.f, 0.f) * kM, 40.f, [&] { return g.stride.grounded && g.stride.pos.z > 2900.f; }) && g.quests.hands == "clock-key", "with the key he swims as far as %.1f %.1f %.1f, holding '%s'", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100, g.quests.hands.c_str());
	CHECKM(r.Walk(OnLand(130.f, 5447.f), 60.f, 200.f) && (r.Walk(r.Of("hall-clock"), 60.f, 250.f), r.Go(r.Of("hall-clock"), 8.f, [&] { return g.prompt.verb == Verb::Place; }, 0.5f)), "no way from the shore to the clock: %.1f %.1f", g.stride.pos.x / 100, g.stride.pos.y / 100);
	CHECK(r.Press(Verb::Place)); r.Run(0.4f); CHECK(r.At("who-paid") == "hold" && r.Near_("queue-caller", 112.f, 5450.f));
	if (side == 0) { r.Near(g.quests.Current("who-paid")->at, 300.f); r.Stand(g.quests.Current("who-paid")->at, 90.f, [&] { return r.Got("who-paid") == 1; }); r.Run(4.f); r.Lost("who-paid", 1); }
	CHECK(r.Step("who-paid") && r.At("who-paid") == "queue" && r.Speaks("queue-caller", "to the wall"));
	const char* what = side ? "number-wheel" : "closing-bell";
	CHECK(r.Touch(what, Verb::Decide) && !g.asking.choice.empty()); g.Answer(false); r.Run(0.3f); CHECK(g.quests.Chosen("queue").empty());
	CHECK(r.Step("who-paid") && g.quests.Chosen("queue") == (side ? "call" : "tell"));
	CHECK(r.Fall() && r.Reload() && r.At("who-paid") == "lamp-1");
	// Three lamps, one after the other. Told, each of them goes out in his hand. Kept, each of them stays.
	const auto Lit = [&] { int n = 0; for (int i = 1; i <= 3; ++i) { n += r.On(LayerOf(kReach, i)) ? 1 : 0; } return n; };
	for (int i = 0; i < 3; ++i)
	{
		CHECKM(Lit() == (side ? 3 : 3 - i), "after %d lamps %d burn", i, Lit());
		CHECK(r.Step("who-paid") && r.Reload());
	}
	CHECKM(g.quests.Done("who-paid") && Lit() == (side ? 3 : 0), "%d lamps burn at the end", Lit());
	CHECK(r.On(LayerOf(kReach, 0)) == (side == 1) && r.On(LayerOf(kReach, 4)) == (side == 0) && r.On(LayerOf(kReach, 5)) == (side == 1) && g.quests.Quiet("lake-collectors"));
	// Who stands where, and what they say about it.
	CHECK(r.Near_("queue-first", 104.6f, 5450.6f) == (side == 1) && r.Near_("queue-child", 104.4f, 5456.4f) == (side == 1) && r.Near_("queue-mason", -768.4f, 5047.f) == (side == 0));
	CHECK(r.Speaks("queue-caller", side ? "4,104" : "at the back") && r.Speaks("queue-first", side ? "moved up" : "soup is cold") && r.Speaks("queue-child", side ? "ahead of her" : "one room") && r.Speaks("queue-mason", side ? "drew the soup" : "holding up the road") && r.Speaks("queue-soup", side ? "by the doors" : "good night") && r.Speaks("copyist", side ? "Numbers called" : "cross it out"));
	CHECK(r.Goods("queue-soup") == 2 && r.Asks("queue-soup") == 23);
	CHECK(r.Reload() && Lit() == (side ? 3 : 0));
}
void Tell(East& r) { Queue(r, 0); }
void Call(East& r) { Queue(r, 1); }

/** The Coin That Comes Back. */
void Coin(East& r)
{
	Game& g = r.g;
	r.Fresh(r.Of("strand-mender") + Vec3(200.f, 0.f, 0.f));
	CHECK(r.Asked("lost-coin", "strand-mender") && r.Touch("wet-coin", Verb::Lift)); r.Lost("lost-coin", 0);
	CHECK(r.Touch("wet-coin", Verb::Lift));
	// Down the bank and out to the lamp, swimming, with the coin.
	CHECKM(r.Go(r.Of("deep-place"), 90.f, [&] { return g.prompt.verb == Verb::Place; }) && g.stride.gait == Gait::Swim, "he comes as far as %.1f %.1f with '%s'", g.stride.pos.x / 100, g.stride.pos.y / 100, g.quests.hands.c_str());
	CHECK(r.Press(Verb::Place)); r.Run(0.3f); CHECK(r.At("lost-coin") == "dawn"); r.Lost("lost-coin", 0);
	CHECK(r.Step("lost-coin") && r.At("lost-coin") == "prints" && r.Speaks("strand-mender", "same notch"));
	CHECK(r.Touch("wet-1", Verb::Use) && r.Touch("wet-2", Verb::Use)); r.Lost("lost-coin", 2);
	CHECK(r.Out("fare-returners") == 0 && r.Step("lost-coin") && r.At("lost-coin") == "bag");
	CHECK(r.Touch("fare-bag", Verb::Lift)); r.Lost("lost-coin", 0);
	CHECK(!r.On(LayerOf(kReach, 6)) && r.Play("lost-coin") && g.prog.Owns(Weapon::LostFare) && r.On(LayerOf(kReach, 6)));
	CHECK(r.Reload() && r.Speaks("strand-mender", "nearly sorry"));
}

/** Number 212, and what becomes of the two of them either way. */
void Shoe(East& r)
{
	Game& g = r.g;
	r.Fresh(r.Of("queue-213") + Vec3(0.f, 200.f, 0.f));
	CHECK(r.Asked("number-212", "queue-213")); r.Lost("number-212", 0);
	CHECK(r.Step("number-212") && r.At("number-212") == "wife" && r.Reload() && r.Step("number-212") && r.At("number-212") == "soup");
	// A blow spills it, and there is another one.
	CHECK(r.Touch("soup-bowl", Verb::Lift)); r.Lost("number-212", 0);
	CHECK(r.Touch("soup-bowl", Verb::Lift)); r.d.invincible = false; { const int foe = r.d.AddFoe(Foe::Watchman, r.g.stride.pos + Vec3(170.f, 0.f, 0.f), 180.f, 900, 1.f); for (int i = 0; i < 60 * 20 && !g.quests.hands.empty(); ++i) { r.d.hero.hp = std::max(r.d.hero.hp, 60.f); r.Tick(); } if (Fighter* f = r.d.Find(foe)) { f->hp = 0.f; } r.d.ClearFoes(-1); } r.d.invincible = true; r.Run(1.5f);
	CHECKM(g.quests.hands.empty() && r.At("number-212") == "soup" && r.Told("Spilt"), "hit with a bowl of soup he has '%s' in his hands", g.quests.hands.c_str());
	CHECK(r.Touch("soup-bowl", Verb::Lift)); g.quests.Learn("hint-fragile");
	// Down the road with it, at a walk.
	CHECK(r.Go(OnLand(518.f, 5420.f), 40.f, {}, 0.5f)); CHECK(r.Go(OnLand(519.f, 5440.f), 40.f, {}, 0.5f)); CHECK(r.Go(OnLand(513.6f, 5463.f), 40.f, {}, 0.5f));
	CHECKM(r.Go(r.Of("queue-213"), 30.f, [&] { return g.prompt.verb == Verb::Place; }, 0.5f) && g.quests.hands == "soup-bowl", "with the bowl as far as %.1f %.1f", g.stride.pos.x / 100, g.stride.pos.y / 100);
	r.said.clear(); CHECK(r.Press(Verb::Place)); r.Run(0.3f); r.Says("queue-213"); CHECKM(r.At("number-212") == "back" || r.At("number-212") == "done", "with the bowl in her hands he is at %s", r.At("number-212").c_str()); CHECKM(r.Told("queue for"), "%s", "she says nothing about the soup"); CHECK(r.Play("number-212") && r.Reload());
	CHECK(r.Speaks("queue-213", "the shoe and I") && r.Speaks("wife-212", "quite an event"));
	// Told: the queue is gone, and nobody asks for a place in it.
	r.Teleport(r.Of("shrine-stillwater")); g.prog.chosen["queue"] = "tell"; g.quests.changed = true; r.Run(1.5f);
	CHECK(r.Near_("queue-213", 521.6f, 5401.6f)); CHECK(r.Speaks("queue-213", "only ever seen my number")); CHECK(r.Speaks("wife-212", "Four chairs"));
	r.Fresh(r.Of("queue-213")); g.prog.chosen["queue"] = "tell"; g.quests.changed = true; r.Run(0.5f); r.Says("queue-213"); r.Says("queue-213"); CHECK(!g.quests.State("number-212"));
}

/** Two rafts on the shore, for whoever has an oar blade. */
void Rafts(East& r)
{
	r.Fresh(OnLand(-150.f, 5452.f));
	int n = 0; for (const WorkMark& m : r.world.marks) { if (m.kind == MarkKind::Raft && (m.id == "raft-strand" || m.id == "raft-callers")) { ++n; CHECKM(World::WaterAt(m.pos.x, m.pos.y) < m.pos.z + 40.f && World::WaterAt(m.goal.x, m.goal.y) > World::Height(m.goal.x, m.goal.y) + 150.f, "%s lies in the wet or goes nowhere", m.id.c_str()); } }
	CHECKM(n == 2, "%d rafts", n);
}

/** Every weapon of a region that is not told but found: begun, lost and loaded in the middle, won, and still his after that. */
void Finds(East& r, Region here, size_t count, const char* fire)
{
	Game& g = r.g;
	r.Fresh(r.Of(fire) + Vec3(300.f, 0.f, 0.f));
	std::vector<std::string> ids; for (const SourceDef& s : g.quests.sources) { if (s.region == here) { ids.push_back(s.id); } }
	CHECKM(ids.size() == count, "%zu ways to a weapon here", ids.size());
	for (const std::string& id : ids)
	{
		const SourceDef* s = nullptr; for (const SourceDef& k : g.quests.sources) { if (k.id == id) { s = &k; } }
		const QuestDef& d = *g.quests.Def(id); const std::string first = d.steps[0].id; const float t0 = r.time;
		CHECKM(!g.prog.Owns(s->prize) && !g.quests.State(id), "%s: he has it already", id.c_str());
		// Whoever finds a sign or a box needs nobody to send him.
		if (s->kind == Found::Cache) { r.Touch(d.steps[0].targets[0], Verb::Use); r.Run(0.3f); } else { r.Play(id, first); }
		CHECKM(r.At(id) == first, "%s: it does not begin", id.c_str());
		int had = r.Got(id);
		if (s->kind != Found::Marksman && s->kind != Found::Trial && had == 0) { r.Touch(d.steps[0].targets[0], Verb::Use); r.Run(0.3f); had = r.Got(id); CHECKM(had == 1, "%s: the first thing counts as %d", id.c_str(), had); }
		if (!s->stone.empty()) { CHECKM(r.Touch(s->stone, Verb::Trial) && g.trial.source == id, "%s: the stone does not begin it", id.c_str()); r.Run(2.f); }
		r.Lost(id.c_str(), had);
		// What is guarded is taken from those who guard it. The other way is to wait until nobody looks.
		if (!s->guards.empty()) { for (const Encounter& e : r.world.encounters) { if (e.id == s->guards) { r.Near(e.pos, 1300.f); r.Stand(e.pos, 60.f, [&] { return r.Out(s->guards) == 0; }); CHECKM(r.Out(s->guards) == 0, "%s: they still stand", id.c_str()); } } }
		CHECKM(r.Play(id) && g.prog.Owns(s->prize), "%s: %s is not his", id.c_str(), GetWeapon(s->prize).name);
		CHECKM(r.Reload() && g.prog.Owns(s->prize) && g.quests.Done(id), "%s: a reload takes it away", id.c_str());
		std::printf("  %s: %s after %.0f s\n", id.c_str(), GetWeapon(s->prize).name, r.time - t0);
	}
	// Everybody who gave him something has a word about it.
	for (const std::string& id : ids) { const QuestDef& d = *g.quests.Def(id); const Thing* by = d.giver.empty() ? nullptr : r.world.FindThing(d.giver); if (by && by->kind == ThingKind::Resident) { CHECKM(!r.Says(d.giver).empty(), "%s has nothing to say", d.giver.c_str()); } }
}
void SourcesBasalt(East& r) { Finds(r, kMarch, 5, "shrine-basalt"); }
void SourcesLake(East& r) { Finds(r, kReach, 4, "shrine-stillwater"); }
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const std::pair<const char*, void (*)(East&)> parts[] = {{"goods", Goods}, {"pay", Pay}, {"shafts", Shafts}, {"shift", Shift}, {"name", Name}, {"tell", Tell}, {"call", Call}, {"coin", Coin}, {"shoe", Shoe}, {"rafts", Rafts}, {"sources-basalt", SourcesBasalt}, {"sources-lake", SourcesLake}};
	for (const auto& [name, part] : parts) { if (!std::strcmp(what, "all") || !std::strcmp(what, name)) { static East r; part(r); } }
	return Done("east");
}
