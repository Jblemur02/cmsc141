// The ten abilities of the path Craft, each with and without the skill, at 30, 60 and 144 pictures per second, and through a save.
// parts: mend open span trap light walk beam weigh forge yields
#include "craftrig.h"

static const float kRates[] = {1.f / 30.f, 1.f / 60.f, 1.f / 144.f};

/** Field Kit: a broken winch. */
static void Mend(Hands& r)
{
	const size_t w = r.Of(CraftKind::Winch), box = r.Named("box-" + r.C(w).id);
	// Without the skill a smith has to help, and the gate waits.
	r.Fresh();
	CHECK(r.Front(w) && !r.Ready(w) && r.g.prompt.text.find("smith") != std::string::npos);
	r.E(); r.For(1.f); CHECK(!r.S(w).done && r.S(w).open <= 0.f);
	CHECK(r.Front(w) && !r.Ready(w));
	{
		int smith = -1;
		for (size_t i = 0; i < r.world.things.size(); ++i) { if (r.world.things[i].kind == ThingKind::Resident && r.world.things[i].id.find("smith") != std::string::npos && r.g.ThingShown(i)) { smith = static_cast<int>(i); } }
		CHECK(smith >= 0);
		CHECK(r.Beside(r.g.ThingPos(static_cast<size_t>(smith)), 0.f)); r.For(0.2f);
		CHECK(r.Said(NoteKind::Toast, "new pawl") == 1);
		r.Load();
	}
	CHECK(r.Front(w) && r.Ready(w)); r.E(); r.For(3.f); CHECK(r.S(w).done && r.S(w).open >= 1.f);
	// With it, on the spot.
	float took[3] = {};
	for (int k = 0; k < 3; ++k)
	{
		r.Fresh(); r.Learn(Ability::FieldKit); r.step = kRates[k];
		const Vec3 front = r.C(w).shut + YawDir(r.C(w).leafYaw) * 500.f;
		r.Teleport(OnLand(front.x / kM, front.y / kM), r.C(w).leafYaw + 180.f); r.For(0.2f);
		CHECKM(r.Go(r.C(box).pos, 4.f, 180.f) < 0.f, "the gate of %s stands open", r.C(w).id.c_str());
		const int silver = r.g.prog.wardrobe.silver, xp = r.g.prog.xp + 100000 * r.g.prog.level, saves = r.saves;
		CHECK(r.Front(w) && r.Ready(w)); r.E();
		CHECK(r.g.prog.wardrobe.silver >= silver + 30 && r.g.prog.xp + 100000 * r.g.prog.level > xp && r.saves > saves && r.heard[0] > 0 && r.heard[1] > 0);
		const float t = r.time; while (r.S(w).open < 1.f && r.time < t + 9.f) { r.Step(); } took[k] = r.time - t;
		CHECK(!r.About(w));
		r.Load(); CHECK(r.S(w).done && r.S(w).open >= 1.f);
		r.step = 1.f / 60.f;
		r.Teleport(OnLand(front.x / kM, front.y / kM), r.C(w).leafYaw + 180.f); r.For(0.2f);
		CHECKM(r.Go(r.C(box).pos, 6.f, 180.f) > 0.f, "nobody gets into the yard of %s", r.C(w).id.c_str());
		r.For(0.1f); CHECK(r.Ready(box)); const int had = r.g.prog.wardrobe.salvage; r.E(); CHECK(r.g.prog.wardrobe.salvage >= had + 6 && r.S(box).done); r.For(0.1f); CHECK(!r.About(box));
	}
	std::printf("  winch: the gate takes %.2f, %.2f and %.2f s\n", D(took[0]), D(took[1]), D(took[2]));
	CHECK(std::fabs(took[0] - took[2]) < 0.1f);
}

/** Oil Flask: a postern in the wall of a garrison that is awake. */
static void Open(Hands& r)
{
	for (int n = 0; n < 7; ++n)
	{
		const size_t h = r.Of(CraftKind::Hinge, n);
		const Vec3 out = YawDir(r.C(h).yaw);
		int up[2] = {};
		for (const bool with : {false, true})
		{
			r.Fresh(true); if (with) { r.Learn(Ability::OilFlask); }
			const Vec3 at = r.C(h).pos + out * 150.f;
			r.Teleport({at.x, at.y, r.world.Ground(at + Vec3(0.f, 0.f, 150.f), 500.f)}, r.C(h).yaw + 180.f);
			Pad low; low.slide = true; r.Step(low); r.For(0.6f);
			for (Fighter& f : r.d.foes) { f.aware = false; f.doubt = 0.f; f.mind = Mind::Calm; }
			CHECKM(r.Ready(h), "%s offers %s", r.C(h).id.c_str(), r.g.prompt.text.c_str());
			CHECKM(r.world.Ray(at + Vec3(0.f, 0.f, 100.f), at - out * 320.f + Vec3(0.f, 0.f, 100.f)).hit, "%s stands open", r.C(h).id.c_str());
			r.E();
			// What the noise alone does, in the moment after it.
			for (int k = 0; k < 3; ++k) { r.Step(); }
			for (const Fighter& f : r.d.foes) { up[with] += f.Alive() && f.encounter >= kCamps && (f.aware || f.doubt > 0.1f || f.mind != Mind::Calm) ? 1 : 0; }
			r.For(2.4f);
			CHECK(r.S(h).done && !r.world.Ray(at + Vec3(0.f, 0.f, 100.f), at - out * 320.f + Vec3(0.f, 0.f, 100.f)).hit);
			r.Load(); CHECK(r.S(h).open >= 1.f);
		}
		std::printf("  %s: %d of the garrison turn round, with oil %d\n", r.C(h).id.c_str(), up[0], up[1]);
		CHECKM(up[0] >= 2 && up[1] == 0, "%s", r.C(h).id.c_str());
	}
}

/** Quick Splice: over and back on a rope that had parted. */
static void Span(Hands& r)
{
	const size_t s = r.Of(CraftKind::Crossing, 1);
	r.Fresh();
	CHECK(r.Front(s, r.C(s).yaw + 180.f) && !r.Ready(s)); r.E(); r.For(0.3f); CHECK(!r.S(s).done);
	for (const float rate : kRates)
	{
		r.Fresh(); r.Learn(Ability::QuickSplice);
		// From the far end as well.
		CHECK(r.Beside(rate > 0.02f ? r.C(s).goal : r.C(s).pos, r.C(s).yaw + (rate > 0.02f ? 0.f : 180.f)) && r.Ready(s));
		r.E(); CHECK(r.S(s).done); r.Load();
		r.step = rate;
		r.Teleport(r.C(s).pos, r.C(s).yaw); r.For(0.2f);
		const float there = r.Go(r.C(s).goal, 25.f, 110.f);
		CHECKM(there > 0.f, "Ren falls off at %.0f cm of %.0f", D(Dist2D(r.g.stride.pos, r.C(s).pos)), D(Dist2D(r.C(s).goal, r.C(s).pos)));
		const float back = r.Go(r.C(s).pos, 25.f, 110.f);
		std::printf("  crossing: %.1f s there, %.1f s back\n", D(there), D(back)); CHECK(back > 0.f);
	}
}

/** Spring Wire and Recast. */
static void Trap(Hands& r)
{
	const size_t s = r.Of(CraftKind::Stakes);
	const Vec3 mid = r.C(s).pos, out = YawDir(r.C(s).yaw);
	r.Fresh(); CHECK(r.Front(s) && !r.Ready(s)); r.E(); r.For(0.2f); CHECK(r.S(s).left <= 0.f);
	float fell[3] = {}; float down[2] = {};
	// Somebody runs at him, across the line.
	const auto Chase = [&](bool rigged, bool elite)
	{
		r.Fresh(); r.Learn(Ability::SpringWire);
		CHECK(r.Front(s) && r.Ready(s)); if (rigged) { r.E(); CHECK(r.S(s).left > 80.f && r.g.craft.wires == 1); }
		const Vec3 here = mid + out * 420.f, there = mid - out * 420.f;
		r.Teleport(OnLand(here.x / kM, here.y / kM), r.C(s).yaw + 180.f); r.d.ClearFoes(); r.For(0.1f);
		const int id = r.d.AddFoe(Foe::Watchman, OnLand(there.x / kM, there.y / kM), r.C(s).yaw, 7000); Fighter& f = *r.d.Find(id);
		f.aware = true; f.elite = elite; f.hp = f.maxHp = 4000.f; f.guard = f.maxGuard = elite ? 40.f : f.maxGuard;
		return id;
	};
	for (int k = 0; k < 3; ++k)
	{
		const int id = Chase(true, false); r.step = kRates[k];
		const float t = r.time; while (r.d.Find(id)->act != Act::Reel && r.time < t + 6.f) { r.Step(); } fell[k] = r.time - t;
		CHECKM(r.d.Find(id)->act == Act::Reel && r.S(s).left <= 0.f && r.snaps == 1, "nobody trips at %.0f pictures", D(1.f / r.step));
		const float lies = r.time; while (r.d.Find(id)->act == Act::Reel && r.time < lies + 6.f) { r.Step(); } if (k == 1) { down[0] = r.time - lies; }
	}
	{ const int id = Chase(false, false); bool any = false; for (float t = 0.f; t < 3.f; t += r.step) { r.Step(); any = any || r.d.Find(id)->act == Act::Reel; } CHECKM(!any, "he falls over nothing"); }
	{ const int id = Chase(true, true); bool broke = false; for (float t = 0.f; t < 4.f && !broke; t += r.step) { r.Step(); broke = r.d.Find(id)->act == Act::GuardBroken; } CHECKM(broke, "an elite keeps posture over a trip line"); }
	std::printf("  trip line: down after %.2f, %.2f and %.2f s, for %.1f s\n", D(fell[0]), D(fell[1]), D(fell[2]), D(down[0]));
	CHECK(std::fabs(fell[0] - fell[2]) < 0.2f && down[0] > 2.f);
	// Two lines between rests, and a line goes slack by itself. Tool time stretches it.
	r.Fresh(); r.Learn(Ability::SpringWire); CHECK(!r.g.book.Has(Ability::Recast));
	CHECK(r.Front(s)); r.E(); const float plain = r.S(s).left; r.Step(); CHECK(r.Ready(s)); r.E(); CHECK(r.S(s).left <= 0.f && r.g.craft.wires == 1);
	r.Step(); r.E(); CHECK(r.S(s).left > 0.f && r.g.craft.wires == 0); r.For(plain + 0.5f); CHECK(r.S(s).left <= 0.f && r.Said(NoteKind::Toast, "slack") == 1 && !r.Ready(s));
	r.Sleep(); CHECK(r.g.craft.wires == kWires);
	// Recast: the same line comes back into the pouch.
	r.Fresh(); r.Learn(Ability::Recast);
	CHECK(r.Front(s)); r.E(); CHECK(r.g.craft.wires == 1); r.Step(); CHECK(r.Ready(s) && r.g.prompt.text.find("Take") == 0); r.E(); CHECK(r.S(s).left <= 0.f && r.g.craft.wires == 2);
	r.Fresh(); r.Learn(Stat::ToolTime); r.Learn(Ability::SpringWire); CHECK(r.Front(s)); r.E(); CHECKM(r.S(s).left > plain * 1.05f, "%.1f s against %.1f", D(r.S(s).left), D(plain));
}

/** Dry Powder: a beacon in the rain, and no element. */
static void Light(Hands& r)
{
	for (int n = 0; n < 7; ++n)
	{
		const size_t b = r.Of(CraftKind::Beacon, n);
		const Vec3 far_ = r.C(b).pos + Vec3(26000.f, 0.f, 0.f);
		r.Fresh(); r.g.prog.elements = 1u; const size_t lamps = r.g.MapEyes().size();
		CHECKM(r.Front(b) && !r.Ready(b), "%s: %s", r.C(b).id.c_str(), r.g.prompt.text.c_str()); r.E(); r.For(0.2f); CHECK(!r.g.CraftDone(b) && !r.g.MapSeen(far_));
		r.Learn(Ability::DryPowder); CHECK(r.Front(b) && r.Ready(b)); const int xp = r.g.prog.xp + 100000 * r.g.prog.level; r.E();
		CHECK(r.g.CraftDone(b) && r.g.prog.xp + 100000 * r.g.prog.level > xp && r.g.prog.marks.count(r.C(b).mark) == 1 && r.g.MapEyes().size() == lamps + 1);
		r.Load(); CHECK(r.g.CraftDone(b)); r.Teleport(r.world.start); CHECK(r.g.MapSeen(far_)); r.Step(); CHECK(r.saves > 0);
	}
}

/** Splint: to the healer on his own feet. */
static void Lead(Hands& r)
{
	const size_t h = r.Of(CraftKind::Wounded, 4);
	r.Fresh(); CHECK(r.Front(h) && !r.Ready(h)); r.E(); r.For(0.5f); CHECK(r.g.craft.walker < 0);
	{ bool lies = false; for (const Game::Extra& e : r.g.extras) { lies = lies || (e.low && Dist2D(e.pos, r.C(h).pos) < 5.f); } CHECKM(lies, "nobody lies there"); }
	for (const float rate : kRates)
	{
		r.Fresh(); r.Learn(Ability::Splint); CHECK(r.Front(h) && r.Ready(h)); r.E(); CHECK(r.g.craft.walker == static_cast<int>(h));
		const float held = r.g.craft.splint; const int silver = r.g.prog.wardrobe.silver, saves = r.saves;
		r.step = rate;
		const float took = r.Go(r.C(h).goal, 40.f, 260.f); CHECK(took > 0.f); r.For(14.f);
		std::printf("  splint: %.0f s, Ren is there after %.1f s, and so is he with %.0f s left\n", D(held), D(took), D(r.g.craft.splint));
		CHECKM(r.S(h).done && r.g.prog.wardrobe.silver == silver + r.g.RepairYield(70) && r.saves > saves, "he stands %.0f cm from the healer", D(Dist2D(r.g.craft.pos, r.C(h).goal)));
		r.Load(); r.For(0.3f); CHECK(r.S(h).done); for (const Game::Extra& e : r.g.extras) { CHECK(Dist2D(e.pos, r.C(h).pos) > 5.f); }
	}
	// Dawdling: he sits down where he is, and another splint holds again. Tool time gives him longer.
	r.Fresh(); r.Learn(Ability::Splint); CHECK(r.Front(h)); r.E(); const float held = r.g.craft.splint;
	r.Go(Mix(r.C(h).pos, r.C(h).goal, 0.4f), 12.f, 100.f); r.For(held + 1.f); CHECK(r.g.craft.walker < 0 && !r.S(h).done && Dist2D(r.S(h).at, r.C(h).pos) > 500.f);
	CHECK(r.Front(h) && r.Ready(h)); r.E(); CHECK(r.g.craft.walker == static_cast<int>(h));
	r.Fresh(); r.Learn(Stat::ToolTime); r.Learn(Ability::Splint); CHECK(r.Front(h)); r.E(); CHECK(r.g.craft.splint > held * 1.05f);
}

/** Mirror Polish: the light goes where he looks. */
static void Beam(Hands& r)
{
	for (int n = 0; n < 6; ++n)
	{
		const size_t m = r.Of(CraftKind::Mirror, n);
		const WorkMark& eye = r.world.marks[static_cast<size_t>([&] { r.Fresh(); return r.S(m).mark; }())];
		CHECK(r.Front(m, r.C(m).yaw) && !r.Ready(m)); r.E(); r.For(0.3f); CHECK(r.g.craft.beam < 0);
		float took[3] = {};
		for (int k = 0; k < 3; ++k)
		{
			r.Fresh(); r.Learn(Ability::MirrorPolish); r.g.prog.elements = 1u; CHECK(r.Front(m, r.C(m).yaw) && r.Ready(m)); r.E(); CHECK(r.g.craft.beam == static_cast<int>(m));
			r.step = kRates[k];
			// Looking elsewhere does nothing.
			for (float t = 0.f; t < 1.f; t += r.step) { r.Look(r.C(m).pos - YawDir(r.C(m).yaw) * 2000.f + Vec3(0.f, 0.f, 900.f)); r.Step(); } CHECK(!r.g.CraftDone(m));
			const float t = r.time; while (!r.g.CraftDone(m) && r.time < t + 5.f) { r.Look(eye.Heart()); r.Step(); } took[k] = r.time - t;
			CHECKM(r.g.CraftDone(m), "%s: the light ends %.0f cm from the eye", r.C(m).id.c_str(), D(Dist(r.g.craft.spot, eye.Heart())));
			r.step = 1.f / 60.f; r.For(3.f); const size_t box = r.Named("box-" + r.C(m).mark);
			CHECK(r.g.marks.works[static_cast<size_t>(r.S(m).gate)] >= 1.f && r.Go(r.C(box).pos + YawDir(r.C(box).yaw) * 900.f, 8.f, 120.f, true) > 0.f && r.Go(r.C(box).pos, 6.f, 150.f) > 0.f && r.Ready(box));
		}
		std::printf("  %s opens after %.2f, %.2f and %.2f s\n", eye.id.c_str(), D(took[0]), D(took[1]), D(took[2])); CHECK(std::fabs(took[0] - took[2]) < 0.15f);
	}
	// Once between rests.
	const size_t m = r.Of(CraftKind::Mirror, 3);
	r.Fresh(); r.Learn(Ability::MirrorPolish); CHECK(r.Front(m, r.C(m).yaw)); r.E(); const float shine = r.g.craft.shine; r.g.lens.pitch = 20.f; r.g.lens.yaw = r.C(m).yaw + 180.f; r.For(shine + 0.3f);
	CHECK(!r.g.CraftDone(m) && r.About(m) && !r.Ready(m)); r.Sleep(); r.Step(); CHECK(r.Ready(m));
	r.Fresh(); r.Learn(Stat::ToolTime); r.Learn(Ability::MirrorPolish); CHECK(r.Front(m, r.C(m).yaw)); r.E(); CHECK(r.g.craft.shine > shine * 1.05f);
}

/** Counterweight: a plate that is held for good. */
static void Weigh(Hands& r)
{
	for (int n = 0; n < 6; ++n)
	{
		const size_t p = r.Of(CraftKind::Plate, n); const std::string id = r.C(p).mark;
		for (const float rate : kRates)
		{
			r.Fresh(); r.step = rate;
			const size_t gate = static_cast<size_t>(r.S(p).gate), box = r.Named("box-" + id);
			const auto On = [&] { r.Teleport(r.C(p).pos + Vec3(0.f, 0.f, 16.f), r.C(p).yaw); r.For(3.f); };
			CHECK(r.g.marks.works[gate] <= 0.f);
			// His own weight holds it, and nothing longer than he does. Nobody is fast enough.
			On(); CHECKM(r.g.marks.works[gate] >= 1.f && r.heard[0] >= 2 && !r.Ready(p) && r.About(p), "%s: the gate stands at %.2f", id.c_str(), D(r.g.marks.works[gate]));
			r.E();
			CHECKM(r.Go(r.C(box).pos, 4.f, 180.f) < 0.f, "%s: in before the gate falls", id.c_str()); CHECK(r.g.marks.works[gate] <= 0.f && !r.g.CraftDone(p));
			// The pack stays, and so does the gate.
			r.Learn(Ability::Counterweight); On(); CHECK(r.Ready(p)); r.E(); r.step = 1.f / 60.f;
			r.For(1.f); CHECK(r.g.CraftDone(p) && r.g.prog.marks.count(id) == 1); r.Load(); CHECK(r.g.marks.works[gate] >= 1.f);
			r.Teleport(r.C(p).pos + Vec3(0.f, 0.f, 16.f), r.C(p).yaw); r.For(0.2f);
			CHECKM(r.Go(r.C(box).pos + YawDir(r.C(box).yaw) * 900.f, 6.f, 120.f, true) > 0.f && r.Go(r.C(box).pos, 6.f, 150.f) > 0.f && r.Ready(box), "%s: the box stays out of reach", id.c_str());
			Cast cast; cast.Tick(1.f / 60.f, r.g); int packs = 0; for (const Model& o : cast.models) { packs += o.mesh == static_cast<int>(Piece::Sacks) && Dist2D(o.pos, r.C(p).pos) < 5.f ? 1 : 0; } CHECK(packs == 1);
		}
	}
	// A gust from the Crown of Dust does the same without the skill.
	for (int n = 0; n < 6; ++n)
	{
		const size_t p = r.Of(CraftKind::Plate, n);
		r.Fresh(); r.Hold(Weapon::CrownOfDust);
		CHECK(r.Beside(r.C(p).pos, r.C(p).yaw, 260.f, 340.f) && !r.g.CraftDone(p));
		Pad heavy; heavy.heavy = heavy.heavyHeld = true; r.Step(heavy); heavy.heavy = false; r.For(0.45f, heavy); r.For(2.f);
		CHECKM(r.g.CraftDone(p), "%s does not answer to the Crown of Dust", r.C(p).mark.c_str());
		r.For(3.f); CHECK(r.g.marks.works[static_cast<size_t>(r.S(p).gate)] >= 1.f);
	}
}

/** Masterwork: an edge on a trophy that is not mastered. */
static void Forge(Hands& r)
{
	const size_t b = r.Of(CraftKind::Bench);
	const Weapon one = static_cast<Weapon>(3), two = static_cast<Weapon>(7);
	r.Fresh(); r.Hold(one); CHECK(r.Front(b) && !r.Ready(b)); r.E(); CHECK(r.d.hero.modifier[3] == 0 && !r.g.SetModifier(one, 1));
	r.Learn(Ability::Masterwork); CHECK(r.Front(b) && r.Ready(b) && r.g.prompt.text.find(GetWeapon(one).mods[0].name) != std::string::npos);
	r.E(); CHECK(r.d.hero.modifier[3] == 1 && r.g.prog.master == one); r.Step(); r.E(); CHECK(r.d.hero.modifier[3] == 2);
	// The save keeps the edge. The book of this rig is not in it, so for a moment he has the edge without the skill, and it does nothing.
	r.Load(); CHECKM(r.d.hero.modifier[3] == 0 && r.g.prog.master == one, "without the skill the edge is %d", r.d.hero.modifier[3]);
	r.Learn(Ability::Masterwork); r.Hold(Weapon::Refrain); r.Hold(one); CHECKM(r.d.hero.modifier[3] == 2, "a save keeps %d", r.d.hero.modifier[3]);
	// One at a time.
	r.Hold(two); CHECK(r.Front(b) && r.Ready(b)); r.E(); CHECK(r.d.hero.modifier[7] == 1 && r.d.hero.modifier[3] == 0);
	r.Step(); r.E(); r.Step(); r.E(); CHECK(r.d.hero.modifier[7] == 0 && r.g.prog.master == Weapon::Count);
	// What the plain sword is cannot be changed.
	r.Hold(Weapon::Refrain); CHECK(r.About(b) && !r.Ready(b));
}

/** The three small upgrades of the path: more for a repair, more out of a box, and longer with every tool. */
static void Yields(Hands& r)
{
	const size_t w = r.Of(CraftKind::Winch), box = r.Named("box-" + r.C(w).id);
	int silver[2] = {}, scrap[2] = {};
	for (const bool with : {false, true})
	{
		r.Fresh(); if (with) { r.Learn(Stat::RepairYield); r.Learn(Stat::SalvageYield); } r.Learn(Ability::FieldKit);
		silver[with] = -r.g.prog.wardrobe.silver; CHECK(r.Front(w)); r.E(); silver[with] += r.g.prog.wardrobe.silver; r.For(3.f);
		scrap[with] = -r.g.prog.wardrobe.salvage; CHECK(r.Front(box)); r.E(); scrap[with] += r.g.prog.wardrobe.salvage;
	}
	std::printf("  a winch pays %d and %d silver, a box %d and %d salvage\n", silver[0], silver[1], scrap[0], scrap[1]);
	CHECK(silver[1] > silver[0] && scrap[1] > scrap[0]);
	// The skill page no longer warns about them.
	for (int a = static_cast<int>(Ability::FieldKit); a <= static_cast<int>(Ability::Masterwork); ++a) { CHECK(Acts(static_cast<Ability>(a))); }
}

int main(int argc, char** argv)
{
	const std::string part = argc > 1 ? argv[1] : "";
	const struct { const char* name; void (*run)(Hands&); } all[] = {{"mend", Mend}, {"open", Open}, {"span", Span}, {"trap", Trap}, {"light", Light}, {"walk", Lead}, {"beam", Beam}, {"weigh", Weigh}, {"forge", Forge}, {"yields", Yields}};
	Hands r;
	for (const auto& p : all) { if (part.empty() || part == p.name) { p.run(r); } }
	return Done("craft");
}
