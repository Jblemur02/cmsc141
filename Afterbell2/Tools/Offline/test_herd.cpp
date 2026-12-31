// Where the elements and the mounts meet: six animals on ice, on a raft, beside a wall, on a stair that rises and at a burning
// creeper; casts while one of them waits, comes or carries her; the hands on the keys; and one save with all of it inside.
//   test_herd ice | stone | river | shy | hands | keep      (all six without an argument)
#include "ab/Cast.h"
#include "ab/Prefs.h"
#include "rig.h"
#include <cstring>
using namespace ab;

static double D(float v) { return static_cast<double>(v); }
static const char* Name(int m) { return GetMount(static_cast<Mount>(m)).name; }

/** The far shore's raft, its root and its watch fire, set down on the first shore. */
static void Extra(World& w)
{
	const auto Bare = [&w](float x, float y, float metres)
	{
		const Vec3 at = OnLand(x, y);
		const auto Close = [&](const Vec3& p) { return Dist2D(p, at) < metres * kM; };
		w.items.erase(std::remove_if(w.items.begin(), w.items.end(), [&](const Placement& i) { return Close(i.pos); }), w.items.end());
		w.things.erase(std::remove_if(w.things.begin(), w.things.end(), [&](const Thing& t) { return t.kind != ThingKind::Shrine && Close(t.pos); }), w.things.end());
		w.encounters.erase(std::remove_if(w.encounters.begin(), w.encounters.end(), [&](const Encounter& e) { return Close(e.pos); }), w.encounters.end());
	};
	Bare(400.f, 232.f, 40.f);
	{ Fieldwork p(w, 408.f, 211.f, 120.f, 3.f); WorkMark& m = p.Add(MarkKind::Raft, "t-raft", "Stranded raft", "", 0.f, 0.f); m.goal = p.At(50.f, 0.f); }
	Bare(44.f, -272.f, 18.f);
	{ Fieldwork p(w, 44.f, -272.f, 0.f, 16.f); p.Add(MarkKind::Root, "t-root", "Old root", "", -4.f, 0.f); }
	Bare(404.f, -140.f, 16.f);
	{ Fieldwork p(w, 404.f, -140.f, 0.f, 14.f); p.Put(Piece::GateFrame, 0.f, 0.f); p.Move("t-dam", Piece::Portcullis, 0.f, 0.f, 0.f, 2.9f, "The gate goes up."); p.Add(MarkKind::Brazier, "t-bowl", "Watch fire", "t-dam", 4.f, 4.f).element = Element::Water; }
}

/** How one animal stands. Bad only after half a second of it, because everything may take a moment to settle. */
struct Watch
{
	float hang = 0.f, stone = 0.f, wet = 0.f;       // seconds in a row
	float worst[3] = {};
	void Look(const Rig& r, const Steed& s, float dt)
	{
		const bool stands = s.state == Ride::Waiting;
		const float g = r.world.Ground(s.pos + Vec3(0.f, 0.f, 60.f), 2000.f);
		const auto Count = [dt](bool bad, float& now, float& most) { now = bad ? now + dt : 0.f; most = std::max(most, now); };
		Count(stands && std::fabs(g - s.pos.z) > 25.f, hang, worst[0]);
		Count(stands && !r.world.Free(s.pos + Vec3(0.f, 0.f, 62.f), 40.f, 120.f), stone, worst[1]);
		Count(stands && World::Height(s.pos.x, s.pos.y) < r.g.WaterLevel(s.pos) - 60.f && s.pos.z < r.g.WaterLevel(s.pos) - 20.f, wet, worst[2]);
	}
	bool Fine() const { return worst[0] < 0.5f && worst[1] < 0.5f && worst[2] < 0.5f; }
	std::string Say() const { char b[96]; std::snprintf(b, sizeof(b), "%.1f s off the ground, %.1f s in stone, %.1f s in the water", D(worst[0]), D(worst[1]), D(worst[2])); return b; }
};

struct Play : Rig
{
	Watch steed, guest;
	bool swam = false, ashore = false;
	int casts = 0, walls = 0;
	Play() : Rig(&Extra) { Fresh(); }
	void Fresh()
	{
		g.NewGame(); g.SkipIntro(); said.clear();
		g.prog.elements = 0xff; g.prog.mounts = (1u << kMounts) - 1u; g.duel.invincible = true; g.duel.foes.clear(); g.tideLeft = 1e9f;
		Mark();
	}
	void Mark() { steed = guest = Watch(); swam = ashore = false; casts = walls = 0; }
	void Tick(const Pad& p = {})
	{
		Rig::Tick(p);
		steed.Look(*this, g.steed, 1.f / 60.f); guest.Look(*this, g.guest, 1.f / 60.f);
		swam = swam || g.stride.gait == Gait::Swim;
		for (const Event& e : g.events) { casts += e.type == Ev::Cast ? 1 : 0; walls += e.type == Ev::Raise && e.b != 2 ? 1 : 0; ashore = ashore || (e.type == Ev::Thaw && e.tag == std::string_view("ashore")); }
	}
	void Run(float s, const Pad& p = {}) { for (float t = 0.f; t < s; t += 1.f / 60.f) { Tick(p); } }
	const WorkMark& Of(const std::string& id) const { for (const WorkMark& m : world.marks) { if (m.id == id) { return m; } } return world.marks[0]; }
	size_t Index(const std::string& id) const { return static_cast<size_t>(&Of(id) - world.marks.data()); }
	bool On(const std::string& id) const { return g.marks.marks[Index(id)].on; }
	void Stand(const Vec3& at, float yaw)
	{
		Vec3 p = at;
		const float z = world.Ground(at + Vec3(0.f, 0.f, 160.f), 700.f);
		if (z > -1e8f) { p.z = z; }
		Teleport(p, yaw); g.lens.yaw = yaw; g.lens.pitch = -5.f; Run(0.25f); g.duel.ClearFoes(-1);
	}
	void Look(const Vec3& p) { for (int i = 0; i < 6; ++i) { const Vec3 d = p - g.lens.eye; g.lens.yaw = DirYaw(d); g.lens.pitch = std::atan2(d.z, Len2D(d)) / kDeg; Tick(); } }
	void Throw(Element e, bool other = false)
	{
		g.TakeElement(e); g.duel.hero.elementCool[static_cast<int>(e)] = 0.f; g.duel.hero.elementOther[static_cast<int>(e)] = other;
		for (int i = 0; i < 60 && g.duel.hero.act != Act::Free; ++i) { Tick(); }
		Pad p; p.cast = true; p.castOther = other; Tick(p);
	}
	void Key() { Pad p; p.mount = true; Tick(p); }
	/** In the saddle of mount m, at this place. */
	bool Up(int m, const Vec3& at, float yaw)
	{
		Stand(at, yaw);
		g.prog.mount = static_cast<Mount>(m); g.steed.who = g.prog.mount;
		g.steed.Wait(g.stride.pos + YawRight(yaw) * 110.f, yaw);
		Key(); Run(0.6f);
		return g.Riding() && g.steed.who == g.prog.mount;
	}
	void Brake() { Pad p; p.slideHeld = true; for (int i = 0; i < 240 && g.stride.Pace() > 5.f; ++i) { Tick(p); } }
	/** Rides or walks towards a point until she is this near to it. */
	bool To(const Vec3& to, float near, float seconds, bool sprint = true)
	{
		for (float t = 0.f; t < seconds; t += 1.f / 60.f)
		{
			if (Dist2D(g.stride.pos, to) < near) { return true; }
			Pad p; p.move = Norm(Flat(to - g.stride.pos)); p.sprint = sprint; g.lens.yaw = DirYaw(p.move); Tick(p);
		}
		return false;
	}
	bool Dry(const Vec3& p) const { return World::Height(p.x, p.y) > g.WaterLevel(p) + 10.f; }
};

// --- Ice --------------------------------------------------------------------------------------------------------------
static void Ice(Play& r)
{
	const WorkMark ford = r.Of("ford-river");
	const Vec3 out = Norm(Flat(ford.goal - ford.pos));
	const float len = Dist2D(ford.pos, ford.goal);
	const auto Mid = [&](int m, float share)
	{
		r.Fresh();
		const bool up = r.Up(m, ford.pos, ford.yaw);
		r.Look(ford.goal); r.Throw(Element::Frost); r.Run(0.4f);
		const bool there = r.To(ford.pos + out * (len * share), 160.f, 4.f);
		r.Brake();
		return up && there && r.world.LooseUnder(r.g.stride.pos) >= Game::kIceKey;
	};
	for (int m = 0; m < kMounts; ++m)
	{
		// Over it at a gallop. Ice is firm from one bank to the other, whatever lies on the bed below.
		r.Fresh();
		CHECK(r.Up(m, ford.pos, ford.yaw));
		r.Look(ford.goal); r.Throw(Element::Frost); CHECKM(r.g.Riding(), "%s: the cast took her out of the saddle", Name(m)); r.Run(0.4f);
		const float from = r.time;
		int on = 0, firm = 0;
		float low = 1e9f;
		while (r.time < from + 8.f && Dist2D(r.g.stride.pos, ford.goal) > 200.f)
		{
			Pad p; p.move = Norm(Flat(ford.goal - r.g.stride.pos)); p.sprint = true; r.Tick(p);
			low = std::min(low, r.g.stride.pos.z - World::WaterAt(r.g.stride.pos.x, r.g.stride.pos.y));
			// At the banks the ice only laps over the land.
			if (r.world.LooseUnder(r.g.stride.pos) >= Game::kIceKey && World::Height(r.g.stride.pos.x, r.g.stride.pos.y) < World::WaterAt(r.g.stride.pos.x, r.g.stride.pos.y) - 20.f) { ++on; firm += GoingAt(r.g.stride.pos, r.g.stride.floorTags, World::WaterAt(r.g.stride.pos.x, r.g.stride.pos.y)) == Going::Firm && StuffAt(r.g.stride.pos, r.g.stride.floorTags, World::WaterAt(r.g.stride.pos.x, r.g.stride.pos.y)) == Stuff::Stone ? 1 : 0; }
		}
		CHECKM(r.g.Riding() && low > -12.f && !r.swam, "%s got wet, %.0f cm", Name(m), D(low));
		CHECKM(on > 60 && firm == on, "%s: %d of %d frames on the ice were firm", Name(m), firm, on);
		r.Run(0.3f); CHECKM(r.g.prog.marks.count("ford-river") == 1, "crossing on %s does not count", Name(m));
		std::printf("  %s crosses the frozen ford in %.1f s\n", Name(m), D(r.time - from));

		// In the saddle when it gives way. Both are put ashore, and nothing is forgotten on the way.
		CHECK(Mid(m, 0.4f));
		r.g.footing.wind = 0.3f; r.g.footing.spent = true;
		r.Mark();
		for (int i = 0; i < 900 && !r.ashore; ++i) { r.Tick(); }
		const float breath = r.g.footing.wind;
		r.Run(1.f);
		CHECKM(r.ashore && !r.swam && r.g.stride.grounded && r.Dry(r.g.stride.pos), "%s: Ren is not on the bank", Name(m));
		CHECKM(r.g.steed.Out() && r.g.steed.who == static_cast<Mount>(m), "%s went down with the ice", Name(m));
		CHECKM(r.g.Riding() || (r.g.steed.state == Ride::Waiting && r.Dry(r.g.steed.pos) && Dist2D(r.g.steed.pos, r.g.stride.pos) < 900.f && Dist2D(r.g.steed.pos, r.g.stride.pos) > 90.f), "%s stands %.0f cm from her", Name(m), D(Dist2D(r.g.steed.pos, r.g.stride.pos)));
		CHECKM(breath < 0.95f, "%s: the river gave the breath back, %.2f", Name(m), D(breath));
		CHECKM(r.steed.Fine(), "%s: %s", Name(m), r.steed.Say().c_str());

		// On her own feet in the middle, the animal beside her. The same, and not both on one spot.
		CHECK(Mid(m, 0.4f)); r.Key(); r.Run(0.6f); CHECK(!r.g.Riding());
		r.Mark(); r.Run(9.f);
		CHECKM(!r.swam && r.Dry(r.g.stride.pos) && r.g.steed.Out() && r.Dry(r.g.steed.pos), "%s: dry %d and %d", Name(m), r.Dry(r.g.stride.pos) ? 1 : 0, r.Dry(r.g.steed.pos) ? 1 : 0);
		CHECKM(Dist2D(r.g.stride.pos, r.g.steed.pos) > 70.f, "%s and Ren share %.0f cm", Name(m), D(Dist2D(r.g.stride.pos, r.g.steed.pos)));
		CHECKM(r.steed.Fine(), "%s left on the ice: %s", Name(m), r.steed.Say().c_str());

		// Getting up at the very moment it goes.
		for (const float early : {0.05f, 0.2f, 0.34f})
		{
			CHECK(Mid(m, 0.4f)); r.Key(); r.Run(0.6f); r.Mark();
			bool pressed = false;
			for (int i = 0; i < 700 && !pressed; ++i)
			{
				float left = 9.f;
				for (const MarkRun::Ice& e : r.g.marks.ice) { if (std::fabs(Dot(e.pos - r.g.stride.pos, out)) < 97.f) { left = std::min(left, kIceTime - e.t); } }
				Pad p; p.mount = pressed = left < early; r.Tick(p);
			}
			r.Run(4.f);
			CHECKM(pressed && !r.swam && r.Dry(r.g.stride.pos) && r.g.steed.Out() && r.Dry(r.g.steed.pos), "%s, a mount key %.2f s before the end: pressed %d, swam %d, she is dry %d, it is out %d and dry %d", Name(m), D(early), pressed ? 1 : 0, r.swam ? 1 : 0, r.Dry(r.g.stride.pos) ? 1 : 0, r.g.steed.Out() ? 1 : 0, r.Dry(r.g.steed.pos) ? 1 : 0);
			CHECKM(r.steed.Fine() && r.g.Riding() == r.g.stride.Riding(), "%s, late in the saddle: %s", Name(m), r.steed.Say().c_str());
		}

		// Called from the middle of the ice, early and late: it waits where the ground will still be there afterwards.
		for (const float after : {0.f, 2.5f, 5.5f})
		{
			r.Fresh(); r.Stand(ford.pos, ford.yaw); r.g.prog.mount = static_cast<Mount>(m); r.g.steed.Reset();
			r.Look(ford.goal); r.Throw(Element::Frost); r.Run(0.5f);
			CHECK(r.To(ford.pos + out * 1700.f, 160.f, 4.f)); r.Run(after); r.Mark();
			r.Key();
			bool iced = false;
			for (int i = 0; i < 600; ++i) { r.Tick(); iced = iced || (r.g.steed.state == Ride::Waiting && r.world.LooseUnder(r.g.steed.pos) >= Game::kIceKey); }
			CHECKM(r.g.steed.Out() && !iced && r.steed.Fine() && !r.swam, "%s called to the ice %.1f s later: out %d, on it %d, %s", Name(m), D(after), r.g.steed.Out() ? 1 : 0, iced ? 1 : 0, r.steed.Say().c_str());
			CHECK(r.g.steed.Out() && r.Dry(r.g.steed.pos));
		}

		// One that waits to be met walked out on it. It is on the bank afterwards, and still waits.
		r.Fresh(); r.g.prog.mounts = m == 0 ? 2u : 1u; r.g.prog.mount = m == 0 ? Mount::Bracken : Mount::Sable;
		r.Stand(ford.pos, ford.yaw); r.Look(ford.goal); r.Throw(Element::Frost); r.Run(1.6f);
		const Vec3 far_ = Mix(ford.pos, ford.goal, 0.3f);
		r.g.Introduce(static_cast<Mount>(m), {far_.x, far_.y, World::WaterAt(far_.x, far_.y) + 5.f}, 0.f); r.Mark(); r.Run(9.f);
		CHECKM(r.g.meet.On() && r.g.guest.Out() && r.Dry(r.g.guest.pos) && r.guest.Fine(), "%s, waiting on the ice: %s", Name(m), r.guest.Say().c_str());
	}
	// Down in the canal, where the quays are three metres high on either side, there is a way out as well.
	const WorkMark canal = r.Of("ford-canal");
	for (int m = 0; m < kMounts; ++m)
	{
		r.Fresh(); r.Stand(canal.pos, canal.yaw); r.Look(canal.goal); r.Throw(Element::Frost); r.Run(1.1f);
		Vec3 low = Mix(canal.pos, canal.goal, 0.5f); low.z = World::WaterAt(low.x, low.y) + 6.f;
		r.g.TakeElement(Element::Lightning); r.Teleport(low, canal.yaw); r.g.steed.who = r.g.prog.mount = static_cast<Mount>(m); r.g.steed.Wait(low + YawDir(canal.yaw) * 120.f, canal.yaw); r.Run(0.2f); r.Mark();
		r.Key(); r.Run(0.7f); CHECK(r.g.Riding()); r.Run(9.f);
		CHECKM(!r.swam && r.g.stride.grounded && r.Dry(r.g.stride.pos) && r.g.steed.Out() && r.Dry(r.g.steed.pos) && r.steed.Fine(), "%s in the canal: %s", Name(m), r.steed.Say().c_str());
	}
	// What waits elsewhere is not forgotten when the river sets her down.
	r.Fresh(); r.g.prog.mounts = 1u;
	const Vec3 near = ford.pos - out * 1500.f;
	CHECK(r.Up(0, ford.pos, ford.yaw)); r.g.Introduce(Mount::Slate, OnLand(near.x / kM, near.y / kM), 0.f); r.Tick();
	CHECK(r.g.guest.Out());
	r.Look(ford.goal); r.Throw(Element::Frost); r.Run(0.4f); CHECK(r.To(ford.pos + out * (len * 0.4f), 160.f, 4.f)); r.Brake();
	r.g.meet.trust = 0.f; r.g.meet.told = true;
	for (int i = 0; i < 900 && !r.ashore; ++i) { r.Tick(); }
	CHECK(r.ashore && r.g.meet.On() && r.g.meet.who == Mount::Slate && r.g.meet.told && r.g.guest.Out());
}

// --- Stone: a wall, a stair, a gate ------------------------------------------------------------------------------------
/** Is any part of the animal inside the wall that stands? */
static bool Inside(const Play& r, const Steed& s)
{
	for (const Prop& p : r.g.duel.props)
	{
		if (p.kind != PropKind::Rampart || !p.alive || p.life <= 0.f) { continue; }
		for (const float k : {-75.f, 0.f, 75.f})
		{
			const Vec3 d = s.pos + YawDir(s.yaw) * k - p.pos;
			if (std::fabs(Dot(d, YawDir(p.yaw))) < 60.f && std::fabs(Dot(d, YawRight(p.yaw))) < p.radius + 30.f) { return true; }
		}
	}
	return false;
}
static void Stone(Play& r)
{
	const Vec3 field = OnLand(-387.f, 58.f);
	int up = 0, late = 0;
	for (int m = 0; m < kMounts; ++m)
	{
		// Standing where the wall would come up, either kind of wall, its own or one that is not hers yet.
		for (int k = 0; k < 24; ++k)
		{
			r.Fresh();
			const bool stranger = k % 2 == 1;
			if (stranger) { r.g.prog.mounts = m == 0 ? 2u : 1u; r.g.prog.mount = m == 0 ? Mount::Bracken : Mount::Sable; }
			r.Stand(field, 0.f);
			const Vec3 at = r.g.stride.pos + YawDir(r.g.stride.yaw) * (150.f + 30.f * static_cast<float>(k / 4)) + YawRight(r.g.stride.yaw) * (k % 4 < 2 ? 0.f : 90.f);
			if (stranger) { r.g.Introduce(static_cast<Mount>(m), at, 37.f * static_cast<float>(k)); r.Tick(); }
			else { r.g.steed.who = static_cast<Mount>(m); r.g.steed.Wait(at, 37.f * static_cast<float>(k)); }
			r.Mark(); r.Throw(k % 3 == 2 ? Element::Frost : Element::Stone, k % 3 == 2);
			bool in = false;
			// One that shies away afterwards goes round the wall, and not through it.
			for (int i = 0; i < 90; ++i) { const int had = r.walls; r.Tick(); in = in || (r.walls > had && Inside(r, stranger ? r.g.guest : r.g.steed)); }
			up += r.walls;
			CHECKM(!in && r.steed.Fine() && r.guest.Fine(), "a wall inside %s, %s, place %d", Name(m), stranger ? "who waits to be met" : "who waits for her", k);
		}
		// Called, and the wall goes up while it is on its way.
		for (int k = 0; k < 16; ++k)
		{
			r.Fresh(); r.Stand(field, 0.f); r.g.prog.mount = static_cast<Mount>(m); r.g.steed.Reset();
			r.Key(); CHECK(r.g.steed.state == Ride::Coming);
			r.Run(0.1f * static_cast<float>(k));
			// The wall is aimed at the very spot it is coming to.
			const Vec3 to = r.g.steed.goal; r.g.lens.yaw = DirYaw(to - r.g.stride.pos); r.Mark();
			r.Throw(Element::Stone);
			bool in = false;
			for (int i = 0; i < 260; ++i) { r.Tick(); in = in || (r.g.steed.state == Ride::Waiting && Inside(r, r.g.steed)); }
			late += r.walls;
			CHECKM(!in && r.steed.Fine() && r.g.steed.state == Ride::Waiting, "%s walks into a wall raised %.1f s after the call: %s", Name(m), D(0.1f * static_cast<float>(k)), r.steed.Say().c_str());
		}
		// Jumped off at a gallop, right in front of it: it pulls up before the stone and does not turn up behind it.
		for (const float at : {400.f, 550.f})
		{
			r.Fresh(); r.Stand(field, 0.f); r.Throw(Element::Stone); r.Run(0.5f);
			float wall = 1e9f;
			for (const Prop& p : r.g.duel.props) { if (p.kind == PropKind::Rampart) { wall = p.pos.x; } }
			CHECK(r.Up(m, field - Vec3(1500.f, 0.f, 0.f), 0.f));
			for (int i = 0; i < 300 && wall - r.g.stride.pos.x > at; ++i) { Pad p; p.move = {1.f, 0.f, 0.f}; p.sprint = true; r.Tick(p); }
			CHECKM(r.g.stride.Pace() > 1000.f && !r.world.Free({wall, field.y, field.z + 60.f}, 20.f, 60.f), "pace %.0f, she is at %.0f %.0f", D(r.g.stride.Pace()), D(r.g.stride.pos.x - wall), D(r.g.stride.pos.y - field.y));
			r.Mark(); r.Key(); r.Run(1.2f);
			CHECKM(!r.g.Riding() && r.g.steed.pos.x < wall - 90.f && r.steed.Fine(), "%s stands %.0f cm behind the wall", Name(m), D(r.g.steed.pos.x - wall));
		}
		// In the saddle she raises none.
		CHECK([&] { r.Fresh(); return r.Up(m, field, 0.f); }());
		r.Mark(); r.Throw(Element::Stone); r.Run(0.5f); r.Throw(Element::Frost, true); r.Run(0.5f);
		CHECKM(r.walls == 0 && r.g.Riding(), "%s: %d walls from the saddle", Name(m), r.walls);

		// Everything that moves, with the animal on it, half on it and beside it.
		for (size_t w = 0; w < r.world.works.size(); ++w)
		{
			const Gatework g = r.world.works[w];
			for (int k = 0; k < 18; ++k)
			{
				const bool stranger = k % 2 == 1, rides = k >= 16;
				r.Fresh();
				if (stranger) { r.g.prog.mounts = m == 0 ? 2u : 1u; r.g.prog.mount = m == 0 ? Mount::Bracken : Mount::Sable; }
				const Vec3 ground(g.open.x, g.open.y, World::Height(g.open.x, g.open.y));
				const Vec3 at = rides ? ground : ground + YawDir(g.yaw + 45.f * static_cast<float>(k / 2)) * (k / 2 % 4 == 0 ? 0.f : k / 2 % 4 == 1 ? 90.f : k / 2 % 4 == 2 ? 170.f : 240.f);
				if (!r.world.Free(at + Vec3(0.f, 0.f, 62.f), 44.f, 130.f)) { continue; }
				if (rides && !r.Up(m, at, g.yaw)) { continue; }
				if (!rides)
				{
					r.Stand(ground + YawDir(g.yaw) * 1100.f, g.yaw + 180.f);
					const float z = r.world.Ground(at + Vec3(0.f, 0.f, 100.f), 300.f), yaw = g.yaw + 53.f * static_cast<float>(k);
					if (stranger) { r.g.Introduce(static_cast<Mount>(m), {at.x, at.y, z}, yaw); r.Tick(); }
					else { r.g.steed.who = static_cast<Mount>(m); r.g.steed.Wait({at.x, at.y, z}, yaw); }
				}
				r.Mark();
				for (size_t i = 0; i < r.world.marks.size(); ++i) { if (r.world.marks[i].works == g.id) { r.g.marks.marks[i].on = true; } }
				r.Run(6.f);
				const Steed& s = rides || !stranger ? r.g.steed : r.g.guest;
				CHECKM(r.steed.Fine() && r.guest.Fine() && s.Out(), "%s %s %s, place %d: %s and %s", Name(m), rides ? "ridden on" : "at", g.id.c_str(), k, r.steed.Say().c_str(), r.guest.Say().c_str());
				if (rides) { CHECKM(r.g.Riding() && r.world.Free(r.g.stride.pos + Vec3(0.f, 0.f, 8.f), 30.f, 200.f), "%s ridden on %s", Name(m), g.id.c_str()); }
				// And it can be reached from there: by walking up to it, or with one whistle.
				if (!stranger && !rides) { r.g.prog.mount = static_cast<Mount>(m); r.Key(); r.Run(3.5f); CHECKM(r.g.steed.Out() && r.steed.Fine() && Dist(r.g.steed.pos, r.g.stride.pos) < 900.f, "%s does not come down from %s", Name(m), g.id.c_str()); }
			}
		}
	}
	std::printf("  %d walls beside a standing animal, %d while one was on its way, none in it\n", up, late);
	CHECKM(up >= 40 && late >= 24, "%d and %d walls", up, late);
}

// --- Water and fire ----------------------------------------------------------------------------------------------------
static void River(Play& r)
{
	const WorkMark raft = r.Of("t-raft");
	const int key = Game::kMarkKey + static_cast<int>(r.Index("t-raft"));
	const auto Float = [&](float held) { r.g.marks.marks[r.Index("t-raft")] = {true, 0.f, held}; r.Run(0.1f); };
	for (int m = 0; m < kMounts; ++m)
	{
		// Left on the raft, its own or a stranger: the raft waits for it as it waits for Ren.
		for (const bool stranger : {false, true})
		{
			for (const float way : {0.f, 900.f, 2500.f, 1.0e7f})
			{
				r.Fresh();
				if (stranger) { r.g.prog.mounts = m == 0 ? 2u : 1u; r.g.prog.mount = m == 0 ? Mount::Bracken : Mount::Sable; }
				r.Stand(raft.pos - Norm(Flat(raft.goal - raft.pos)) * 1100.f, raft.yaw);
				Float(way);
				Vec3 deck = r.g.RaftPos(r.Index("t-raft")) + Vec3(0.f, 0.f, 4.f);
				if (stranger) { r.g.Introduce(static_cast<Mount>(m), deck, raft.yaw); r.Tick(); } else { r.g.steed.who = static_cast<Mount>(m); r.g.steed.Wait(deck, raft.yaw); }
				r.Mark(); r.Run(4.f);
				const Steed& s = stranger ? r.g.guest : r.g.steed;
				CHECKM(s.Out() && r.world.LooseUnder(s.pos) == key && r.steed.Fine() && r.guest.Fine(), "%s on the raft, %.0f cm out: %s and %s", Name(m), D(way), r.steed.Say().c_str(), r.guest.Say().c_str());
				CHECKM(Dist2D(s.pos, deck) < 60.f, "%s was carried %.0f cm", Name(m), D(Dist2D(s.pos, deck)));
				if (!stranger && way > 0.f && way < 1.0e6f)
				{
					// Called away, it leaves the raft to the river again.
					r.g.prog.mount = static_cast<Mount>(m); r.Key(); r.Run(4.f);
					CHECKM(r.world.LooseUnder(r.g.steed.pos) != key && r.Dry(r.g.steed.pos) && r.steed.Fine(), "%s stays on the raft: %s", Name(m), r.steed.Say().c_str());
					CHECKM(Dist2D(r.g.RaftPos(r.Index("t-raft")), deck) > 60.f, "the raft stays where %s was", Name(m));
				}
			}
		}
		// Up onto it in the saddle, off beside the mast, and up again.
		r.Fresh();
		const Vec3 out = Norm(Flat(raft.goal - raft.pos));
		CHECK(r.Up(m, raft.pos - out * 900.f, DirYaw(out)));
		Float(300.f);
		CHECKM(r.To(r.g.RaftPos(r.Index("t-raft")), 60.f, 5.f, false), "%s does not get up on the raft", Name(m)); r.Brake();
		const Vec3 deck = r.g.RaftPos(r.Index("t-raft"));
		CHECKM(r.world.LooseUnder(r.g.stride.pos) == key, "%s is not on the raft", Name(m));
		r.Mark(); r.Run(2.f); CHECKM(Dist2D(r.g.RaftPos(r.Index("t-raft")), deck) < 5.f, "the raft goes off with %s", Name(m));
		r.Key(); r.Run(0.7f); CHECK(!r.g.Riding() && r.steed.Fine());
		// She walks ashore and leaves it there.
		CHECK(r.To(raft.pos - out * 900.f, 120.f, 6.f, false)); r.Run(3.f);
		CHECKM(r.steed.Fine() && r.g.steed.Out(), "%s left on the raft: %s", Name(m), r.steed.Say().c_str());

		// Called while she stands on it, close to land and far from it.
		for (const float way : {300.f, 4000.f})
		{
			r.Fresh(); r.Stand(raft.pos - out * 900.f, raft.yaw); Float(way);
			r.Teleport(r.g.RaftPos(r.Index("t-raft")) + Vec3(0.f, 0.f, 6.f), raft.yaw); r.Run(0.3f); r.g.prog.mount = static_cast<Mount>(m); r.g.steed.Reset(); r.Mark();
			r.Key(); r.Run(4.f);
			CHECKM(r.steed.Fine() && (!r.g.steed.Out() || r.Dry(r.g.steed.pos)), "%s called to the raft: %s", Name(m), r.steed.Say().c_str());
		}

		// Under a root when it comes down.
		for (int k = 0; k < 10; ++k)
		{
			r.Fresh();
			const WorkMark root = r.Of("t-root");
			const bool stranger = k % 2 == 1;
			if (stranger) { r.g.prog.mounts = m == 0 ? 2u : 1u; r.g.prog.mount = m == 0 ? Mount::Bracken : Mount::Sable; }
			r.Stand(root.pos + YawDir(root.yaw) * 900.f, root.yaw + 180.f);
			Vec3 at = root.pos + YawDir(root.yaw) * (60.f * static_cast<float>(k / 2)) + YawRight(root.yaw) * (k % 4 < 2 ? 0.f : 60.f);
			at.z = r.world.Ground(at + Vec3(0.f, 0.f, 200.f), 500.f);
			if (!r.world.Free(at + Vec3(0.f, 0.f, 62.f), 44.f, 130.f)) { continue; }
			if (stranger) { r.g.Introduce(static_cast<Mount>(m), at, 70.f); r.Tick(); } else { r.g.steed.who = static_cast<Mount>(m); r.g.steed.Wait(at, 70.f); }
			r.Mark(); r.g.marks.marks[r.Index("t-root")].on = true; r.Run(4.f);
			CHECKM(r.world.SolidCount() > 0 && r.steed.Fine() && r.guest.Fine(), "%s under the root, place %d: %s and %s", Name(m), k, r.steed.Say().c_str(), r.guest.Say().c_str());
		}
		// On a shoal when the tide comes in.
		{
			r.Fresh(); r.g.tideHigh = false;
			Vec3 shoal; bool found = false;
			for (float x = -118000.f; x < -100000.f && !found; x += 700.f)
			{
				for (float y = 38000.f; y < 60000.f && !found; y += 700.f)
				{
					const float z = World::Height(x, y);
					if (z > -30.f || z < -60.f || World::WaterAt(x, y) > 1.f || !r.world.Free({x, y, z + 30.f}, 90.f, 180.f) || std::fabs(r.world.Ground({x, y, z + 100.f}, 300.f) - z) > 4.f) { continue; }
					for (int i = 0; i < 12 && !found; ++i) { const Vec3 q = Vec3(x, y, 0.f) + YawDir(30.f * static_cast<float>(i)) * 2500.f; found = World::Height(q.x, q.y) > 220.f; }
					if (found) { shoal = {x, y, z}; }
				}
			}
			CHECK(found);
			r.Teleport(shoal + Vec3(300.f, 0.f, 0.f)); r.g.steed.who = static_cast<Mount>(m); r.g.steed.Wait(shoal, 0.f); r.Run(1.f);
			CHECKM(Dist2D(r.g.steed.pos, shoal) < 1.f, "%s will not stand in shallow water", Name(m));
			r.g.tideLeft = 0.f; r.Run(2.f); CHECK(r.g.tideHigh);
			CHECKM(r.g.steed.Out() && r.g.WaterLevel(r.g.steed.pos) - r.g.steed.pos.z < HabitOf(static_cast<Mount>(m)).ford + 45.f, "%s stands in %.0f cm of water", Name(m), D(r.g.WaterLevel(r.g.steed.pos) - r.g.steed.pos.z));
		}

		// Fire from the saddle, and through the opening when the creeper has burned away.
		const WorkMark vines = r.Of("vines-dyers");
		for (const float side : {0.f, 180.f})
		{
			r.Fresh();
			const Vec3 dir = YawDir(vines.yaw + side);
			if (!r.world.Free(vines.pos + dir * 420.f + Vec3(0.f, 0.f, 60.f), 60.f, 140.f)) { continue; }
			CHECK(r.Up(m, vines.pos + dir * 420.f, vines.yaw + side + 180.f));
			CHECKM(!r.To(vines.pos - dir * 260.f, 60.f, 2.f, false), "%s walks through the creeper", Name(m));
			r.Look(vines.Heart()); r.Throw(Element::Fire); r.Mark();
			// Pressing on into the flames.
			const bool through = r.To(vines.pos - dir * 260.f, 60.f, 6.f, false);
			CHECKM(r.On("vines-dyers") && through && r.g.Riding(), "%s: burned %d, through %d, in the saddle %d", Name(m), r.On("vines-dyers") ? 1 : 0, through ? 1 : 0, r.g.Riding() ? 1 : 0);
			// The same with the animal waiting right in front of it.
			r.Fresh(); r.Stand(vines.pos + dir * 520.f, vines.yaw + side + 180.f); r.g.steed.who = static_cast<Mount>(m); r.g.steed.Wait(r.world.Ground(vines.pos + dir * 130.f + Vec3(0.f, 0.f, 90.f), 300.f) > -1e8f ? Vec3((vines.pos + dir * 130.f).x, (vines.pos + dir * 130.f).y, r.world.Ground(vines.pos + dir * 130.f + Vec3(0.f, 0.f, 90.f), 300.f)) : vines.pos, vines.yaw);
			r.Look(vines.Heart()); r.Mark(); r.Throw(Element::Fire); r.Run(3.f);
			CHECKM(r.steed.Fine() && r.g.steed.Out(), "%s before the fire: %s", Name(m), r.steed.Say().c_str());
		}
	}
}

// --- Casts while an animal waits, comes or carries her -----------------------------------------------------------------
static void Shy(Play& r)
{
	const Vec3 field = OnLand(-387.f, 58.f);
	int stepped = 0;
	for (int m = 0; m < kMounts; ++m)
	{
		const auto Meet = [&](float far_)
		{
			r.Fresh(); r.g.prog.mounts = m == 0 ? 2u : 1u; r.g.prog.mount = m == 0 ? Mount::Bracken : Mount::Sable;
			r.Stand(field, 0.f); r.g.Introduce(static_cast<Mount>(m), r.g.stride.pos + Vec3(far_, 0.f, 0.f), 180.f); r.Run(2.5f);
		};
		const auto Befriend = [&]
		{
			for (int i = 0; i < 60 * 30 && r.g.prompt.verb != Verb::Greet; ++i) { r.Tick(); }
			if (r.g.prompt.verb != Verb::Greet) { return false; }
			Pad p; p.interact = true; r.Tick(p); r.Run(0.2f);
			return r.g.prog.Has(static_cast<Mount>(m)) && r.g.steed.who == static_cast<Mount>(m);
		};
		// Nothing is thrown: it stays calm.
		Meet(700.f);
		const float calm = r.g.meet.trust; r.Run(0.5f); CHECK(r.g.meet.trust > calm);
		for (int e = 0; e < kElements; ++e)
		{
			// Every power startles it, none hurts it, and patience still wins it.
			Meet(700.f);
			const float trust = r.g.meet.trust; const Vec3 was = r.g.guest.pos;
			r.Throw(static_cast<Element>(e)); int shies = 0; float low = trust;
			for (int i = 0; i < 60; ++i) { r.Tick(); low = std::min(low, r.g.meet.trust); for (const StepEvent& s : r.g.steps) { shies += s.type == Step::Shy ? 1 : 0; } }
			CHECKM(r.casts == 1 && shies >= 1 && low < trust, "%s at %s: %d casts, %d shies, trust %.2f to %.2f", GetElement(static_cast<Element>(e)).name, Name(m), r.casts, shies, D(trust), D(low));
			CHECKM(r.g.meet.On() && r.g.guest.Out() && r.guest.Fine() && Dist2D(r.g.guest.pos, was) < 900.f, "%s: %s is gone, %s", GetElement(static_cast<Element>(e)).name, Name(m), r.guest.Say().c_str());
			stepped += Dist2D(r.g.guest.pos, was) > 60.f ? 1 : 0;
			r.g.duel.ClearFoes(-1); CHECKM(Befriend(), "%s: %s never comes afterwards", GetElement(static_cast<Element>(e)).name, Name(m));
			// Far enough away nobody minds.
			if (m == 0) { Meet(1700.f); const float t0 = r.g.meet.trust; r.Throw(static_cast<Element>(e)); r.Run(0.6f); CHECKM(r.g.meet.trust >= t0, "%s is heard at seventeen metres", GetElement(static_cast<Element>(e)).name); }
		}

		// Called and cast in the same breath, in either order: one animal, one cast, and both happen.
		for (int gap = -30; gap <= 60; gap += 6)
		{
			r.Fresh(); r.Stand(field, 0.f); r.g.prog.mount = static_cast<Mount>(m); r.g.steed.Reset(); r.g.TakeElement(static_cast<Element>((m + gap / 6 + 8) % kElements)); r.Mark();
			for (int i = 0; i < 260; ++i) { Pad p; p.mount = i == 30; p.cast = i == 30 + gap; r.Tick(p); }
			CHECKM(r.casts == 1 && r.g.steed.state == Ride::Waiting && r.steed.Fine() && Dist2D(r.g.steed.pos, r.g.stride.pos) < 700.f && !r.g.guest.Out(), "%s and a cast %d frames after the call: %d casts, state %d, %s", Name(m), gap, r.casts, static_cast<int>(r.g.steed.state), r.steed.Say().c_str());
		}
		// The mount key in the middle of a cast is kept until the hands are free; a cast in mid-swing into the saddle is one cast.
		for (const int gap : {-20, -8, -1, 1, 8, 20})
		{
			r.Fresh(); r.Stand(field, 0.f); r.g.steed.who = r.g.prog.mount = static_cast<Mount>(m); r.g.steed.Wait(r.g.stride.pos + Vec3(0.f, 120.f, 0.f), 0.f); r.g.TakeElement(Element::Wind); r.Mark();
			for (int i = 0; i < 120; ++i) { Pad p; p.mount = i == 30; p.cast = i == 30 + gap; r.Tick(p); }
			CHECKM(r.casts == 1 && r.g.Riding() && r.g.stride.Riding(), "%s, a cast %d frames after the mount key: %d casts, riding %d", Name(m), gap, r.casts, r.g.Riding() ? 1 : 0);
		}
		// All eight from the saddle, both forms, at a canter. She stays up and keeps her way.
		for (int e = 0; e < kElements; ++e)
		{
			for (const bool other : {false, true})
			{
				r.Fresh(); CHECK(r.Up(m, field - Vec3(1500.f, 0.f, 0.f), 0.f));
				Pad on; on.move = {1.f, 0.f, 0.f}; r.Run(1.2f, on); r.Mark();
				const float pace = r.g.stride.Pace();
				r.g.TakeElement(static_cast<Element>(e)); r.g.duel.hero.elementCool[e] = 0.f; r.g.duel.hero.elementOther[e] = other;
				Pad p = on; p.cast = true; p.castOther = other; r.Tick(p); r.Run(0.8f, on);
				const bool wall = (e == static_cast<int>(Element::Stone) && !other) || (e == static_cast<int>(Element::Frost) && other);
				CHECKM(r.g.Riding() && r.walls == 0 && r.casts == (wall ? 0 : 1) && r.g.stride.Pace() > pace * 0.8f, "%s%s from %s: %d casts, %d walls, pace %.0f to %.0f", GetElement(static_cast<Element>(e)).name, other ? ", second form," : "", Name(m), r.casts, r.walls, D(pace), D(r.g.stride.Pace()));
			}
		}
	}
	std::printf("  %d of %d times it took a few steps back from a cast\n", stepped, kMounts * kElements);
	CHECK(stepped > kMounts * kElements / 2);

	// The stag in the snare. No power frees him, moves him or hurts him, and no wall comes up in him. Afterwards he is won as ever.
	r.Fresh(); r.g.prog.mounts = 1u;
	const Vec3 stag = r.world.FindThing("snare-stag")->pos;
	r.Teleport(stag + YawDir(100.f) * 620.f); r.g.duel.invincible = true; r.Run(1.f); r.Clear(120.f);
	// The fight may have carried her a long way along the rim, for longer than an animal of her own would wait. He is still there.
	r.Teleport(stag + YawDir(100.f) * 8000.f); r.Run(14.f); CHECKM(r.g.guest.Out() && r.g.guest.who == Mount::Bracken, "the stag is gone after %.0f s", D(14.f));
	r.Teleport(stag + YawDir(100.f) * 620.f); r.Run(1.f);
	CHECK(r.g.guest.Out() && r.g.guest.who == Mount::Bracken && !r.g.meet.free);
	for (int e = 0; e < kElements; ++e)
	{
		for (const bool other : {false, true})
		{
			r.Look(r.g.guest.pos + Vec3(0.f, 0.f, 100.f)); r.Throw(static_cast<Element>(e), other); r.Run(1.2f);
			CHECKM(r.g.guest.Out() && Dist(r.g.guest.pos, stag) < 60.f && !Inside(r, r.g.guest) && r.world.layers.test(static_cast<size_t>(Layer::SnareSet)), "%s moves the stag %.0f cm", GetElement(static_cast<Element>(e)).name, D(Dist(r.g.guest.pos, stag)));
		}
	}
	for (Prop& p : r.g.duel.props) { p.life = 0.f; }
	for (int i = 1; i <= 3; ++i) { CHECK(r.Touch("snare-rope-" + std::to_string(i), Verb::Use)); }
	r.Run(0.6f); CHECK(r.world.layers.test(static_cast<size_t>(Layer::SnareCut)) && r.g.meet.free);
}

// --- The hands ---------------------------------------------------------------------------------------------------------
static void HandsOn(Play& r)
{
	// Every way to press three or four buttons over each other. One press is never two things.
	const Prefs prefs;
	r.Fresh(); r.Stand(OnLand(-387.f, 58.f), 0.f);
	struct Span { int from, to; };
	static constexpr Span spans[] = {{99, 99}, {2, 4}, {2, 40}, {6, 9}, {6, 30}, {12, 15}, {12, 44}, {24, 27}, {24, 50}};
	static constexpr int n = 9;
	int tried = 0, mounts = 0, casts = 0, seconds = 0, wheels[3] = {};
	for (const bool rides : {false, true})
	{
		if (rides) { CHECK(r.Up(0, OnLand(-387.f, 58.f), 0.f)); }
		for (const bool pad : {false, true})
		{
			static constexpr Bind keys[2][4] = {{Bind::Guard, Bind::Mount, Bind::Element, Bind::Interact}, {Bind::Guard, Bind::Interact, Bind::Heavy, Bind::Jump}};
			for (int c = 0; c < n * n * n * n; ++c)
			{
				const Span held[4] = {spans[c % n], spans[c / n % n], spans[c / n / n % n], spans[c / n / n / n]};
				Controls hands;
				int acts = 0, presses = 0, open = 0;
				bool both = false, turned = false, leaks = false;
				for (int i = 0; i < 60; ++i)
				{
					Hands h; h.gamepad = pad;
					for (int b = 0; b < 4; ++b) { h.down[static_cast<int>(keys[pad ? 1 : 0][b])] = i >= held[b].from && i < held[b].to; presses += b > 0 && i == held[b].from ? 1 : 0; }
					const Pad p = hands.Read(1.f / 60.f, h, r.g, prefs);
					const int two = (p.mount ? 1 : 0) + (p.cast ? 1 : 0) + (p.wheel != 0 ? 1 : 0);
					both = both || two > 1; turned = turned || (p.wheel != 0 && open != 0 && p.wheel != open);
					// What the chord has taken is not also a blow, a leap, a hand or a drink.
					leaks = leaks || (two > 0 && pad && (p.heavy || p.takedown || (p.wheel == 1 && p.jump)));
					acts += (p.mount ? 1 : 0) + (p.cast ? 1 : 0) + (p.wheel != 0 && open == 0 ? 1 : 0) + (p.interact ? 1 : 0) + (p.heal ? 1 : 0) + (p.heavy ? 1 : 0) + (p.takedown ? 1 : 0) + (p.jump ? 1 : 0);
					open = p.wheel; ++wheels[p.wheel]; mounts += p.mount ? 1 : 0; casts += p.cast ? 1 : 0; seconds += p.castOther ? 1 : 0;
				}
				++tried;
				CHECKM(!both && !turned && !leaks && acts <= presses, "%s%s %d-%d, %d-%d, %d-%d, %d-%d: %d things from %d presses, two at once %d, wheel turned %d, leaks %d", pad ? "pad" : "keys", rides ? " in the saddle" : "", held[0].from, held[0].to, held[1].from, held[1].to, held[2].from, held[2].to, held[3].from, held[3].to, acts, presses, both ? 1 : 0, turned ? 1 : 0, leaks ? 1 : 0);
			}
		}
	}
	std::printf("  %d combinations: %d calls, %d casts, %d of them second forms, wheels open for %d and %d frames\n", tried, mounts, casts, seconds, wheels[1], wheels[2]);
	CHECK(mounts > 1000 && casts > 1000 && seconds > 500 && wheels[1] > 10000 && wheels[2] > 10000);

	// The whole way through: the second form out of an open wheel casts what is in her hand. It does not choose as well.
	for (const bool third : {false, true})
	{
		r.Fresh(); r.Stand(OnLand(-387.f, 58.f), 0.f); r.g.TakeElement(Element::Lightning); r.g.duel.hero.elementOther[0] = true; r.g.prog.used[0] = kElementMastery; r.g.prog.trials.insert(FieldId(Element::Lightning)); r.Mark();
		Controls hands; int thrown = -1, wheel = 0;
		for (int i = 0; i < 90; ++i)
		{
			Hands h; h.gamepad = true; h.down[static_cast<int>(Bind::Guard)] = i >= 4 && i < 60; h.down[static_cast<int>(Bind::Heavy)] = i >= 8 && i < 50; h.down[static_cast<int>(Bind::Jump)] = third && i >= 40 && i < 44;
			h.lookX = i > 26 && i < 50 ? 1.f : 0.f;
			r.Tick(hands.Read(1.f / 60.f, h, r.g, prefs)); wheel += r.g.wheel != 0 ? 1 : 0;
			for (const Event& e : r.g.events) { if (e.type == Ev::Cast) { thrown = e.a; } }
		}
		CHECKM(wheel > 5 && r.casts == (third ? 1 : 0) && thrown == (third ? 0 : -1) && (r.g.prog.element == Element::Lightning) == third, "wheel %d frames, %d casts of %d, in her hand %s", wheel, r.casts, thrown, GetElement(r.g.prog.element).name);
	}
	// A trial is run on foot. The one that stands beside her when it begins is no way round that.
	for (const bool on : {false, true})
	{
		r.Fresh(); r.Stand(OnLand(-387.f, 58.f), 0.f); r.g.steed.who = Mount::Sable; r.g.steed.Wait(r.g.stride.pos + Vec3(0.f, 120.f, 0.f), 0.f);
		if (on) { r.g.trial.id = "trial-somewhere"; r.g.trial.limit = 100.f; }
		r.Key(); r.Run(0.7f); CHECK(r.g.Riding() != on && r.g.steed.Out()); r.g.trial = Trial();
	}
	// Down and up again with a cast in between, all by the pad's chords.
	r.Fresh(); CHECK(r.Up(2, OnLand(-387.f, 58.f), 0.f)); r.Mark(); r.g.TakeElement(Element::Water);
	{
		Controls hands; int ups = 0, downs = 0; bool was = true;
		for (int i = 0; i < 240; ++i)
		{
			Hands h; h.gamepad = true; h.down[static_cast<int>(Bind::Guard)] = true;
			h.down[static_cast<int>(Bind::Interact)] = (i >= 20 && i < 25) || (i >= 150 && i < 155);
			h.down[static_cast<int>(Bind::Heavy)] = i >= 22 && i < 28;            // rolled over onto the trigger: not a cast
			if (i >= 80 && i < 85) { h.down[static_cast<int>(Bind::Heavy)] = true; }
			r.Tick(hands.Read(1.f / 60.f, h, r.g, prefs));
			ups += !was && r.g.Riding() ? 1 : 0; downs += was && !r.g.Riding() ? 1 : 0; was = r.g.Riding();
		}
		CHECKM(downs == 1 && ups == 1 && r.casts == 1, "%d down, %d up, %d casts", downs, ups, r.casts);
	}
}

// --- One save with all of it --------------------------------------------------------------------------------------------
static void Keep(Play& r)
{
	const auto Has = [&r](Layer l) { return r.world.layers.test(static_cast<size_t>(l)); };
	const auto Wake = [&r](const std::string& id, Element e)
	{
		const WorkMark m = r.Of(id);
		r.Stand(m.pos + YawDir(m.yaw) * (m.kind == MarkKind::Switch ? 700.f : 300.f), m.yaw + 180.f); r.Look(m.Heart()); r.Throw(e); r.Run(4.5f);
	};
	struct State { bool in, lit, half, toll, cut, dark, stag, wolf; float dam, gate, door; size_t ropes, floes; int lamps; uint32_t mounts; };
	const auto Now = [&]
	{
		const auto Work = [&r](const char* id) { for (size_t i = 0; i < r.world.works.size(); ++i) { if (r.world.works[i].id == id) { return r.g.marks.works[i]; } } return -1.f; };
		State s{r.On("t-bowl"), r.On("bowl-slag-left"), r.On("bowl-slag-right"), r.On("switch-toll"), Has(Layer::SnareCut), Has(Layer::BeaconDark), r.g.prog.Has(Mount::Bracken), r.g.prog.Has(Mount::Rill), Work("t-dam"), Work("gate-slag"), Work("gate-toll"), r.g.prog.quests["snare"].got.size(), r.g.marks.ice.size(), 0, r.g.prog.mounts};
		return s;
	};
	r.Fresh(); r.g.prog.mounts = 1u; r.g.prog.mount = Mount::Sable;
	const State fresh = Now();
	CHECK(!fresh.in && !fresh.lit && !fresh.toll && !fresh.cut && fresh.dark && fresh.dam == 0.f && fresh.door == 0.f);
	const std::string empty = r.g.SaveText();
	// A fire put out, a bowl lit and one still cold, a gate opened by lightning.
	Wake("t-bowl", Element::Water); Wake("bowl-slag-left", Element::Fire); Wake("switch-toll", Element::Lightning);
	// The snare: the poachers are gone and two ropes are cut. The beacon still waits for its oil.
	const Vec3 stag = r.world.FindThing("snare-stag")->pos;
	r.Teleport(stag + YawDir(100.f) * 620.f); r.Run(1.f); r.Clear(120.f); r.Run(1.f);
	CHECK(r.Touch("snare-rope-1", Verb::Use) && r.Touch("snare-rope-2", Verb::Use)); r.Run(0.3f);
	CHECK(r.Touch("beacon-keeper", Verb::Talk) && r.Touch("beacon-oil", Verb::Use)); r.Run(0.3f);
	// And she sits on Sable in the middle of a frozen river.
	const WorkMark ford = r.Of("ford-river");
	CHECK(r.Up(0, ford.pos, ford.yaw)); r.Run(2.2f);
	r.Look(ford.goal); r.Throw(Element::Frost); r.Run(0.4f); CHECK(r.To(Mix(ford.pos, ford.goal, 0.5f), 200.f, 4.f)); r.Brake();
	CHECK(r.g.Riding() && r.world.LooseUnder(r.g.stride.pos) >= Game::kIceKey);
	const State mid = Now();
	CHECKM(mid.in && mid.lit && !mid.half && mid.toll && !mid.cut && mid.dark && mid.ropes == 2 && mid.floes > 5 && mid.dam == 1.f && mid.gate == 0.f && mid.door == 1.f, "bowl %d %d %d, toll %d, ropes %zu, floes %zu, gates %.1f %.1f %.1f", mid.in ? 1 : 0, mid.lit ? 1 : 0, mid.half ? 1 : 0, mid.toll ? 1 : 0, mid.ropes, mid.floes, D(mid.dam), D(mid.gate), D(mid.door));
	const std::string text = r.g.SaveText();
	std::string err;
	// Something else in between, so nothing is left standing by chance; then the same game in a world that never saw any of it.
	CHECK(r.g.LoadGame(empty, "", err)); r.Run(0.3f);
	{ const State s = Now(); CHECK(!s.in && !s.lit && !s.toll && s.ropes == 0 && s.floes == 0 && s.dam == 0.f && s.door == 0.f); }
	Play other;
	for (Play* w : {&r, &other})
	{
		Play& q = *w;
		CHECKM(q.g.LoadGame(text, "", err), "%s", err.c_str()); q.g.duel.invincible = true; q.g.tideLeft = 1e9f; q.Mark(); q.Run(0.5f);
		const auto Work = [&q](const char* id) { for (size_t i = 0; i < q.world.works.size(); ++i) { if (q.world.works[i].id == id) { return q.g.marks.works[i]; } } return -1.f; };
		CHECK(q.On("t-bowl") && q.On("bowl-slag-left") && !q.On("bowl-slag-right") && q.On("switch-toll"));
		CHECK(Work("t-dam") == 1.f && Work("gate-slag") == 0.f && Work("gate-toll") == 1.f);
		CHECK(q.world.layers.test(static_cast<size_t>(Layer::SnareSet)) && !q.world.layers.test(static_cast<size_t>(Layer::SnareCut)) && q.world.layers.test(static_cast<size_t>(Layer::BeaconDark)));
		CHECK(q.g.prog.quests["snare"].got.size() == 2 && q.g.quests.Active("beacon") && q.g.prog.quests["beacon"].step == 1);
		// The ice is not in it, nor is she in the river: ashore, on foot, and Sable comes when she is called.
		CHECK(q.g.marks.ice.empty() && !q.swam && q.g.stride.grounded && q.Dry(q.g.stride.pos) && !q.g.Riding() && !q.g.stride.Riding());
		q.Key(); q.Run(3.5f); CHECK(q.g.steed.state == Ride::Waiting && q.g.steed.who == Mount::Sable && q.Dry(q.g.steed.pos) && q.steed.Fine());
		// The stag is still in the snare, and the third rope frees him.
		q.Teleport(stag + YawDir(100.f) * 900.f); q.Run(1.f); CHECK(q.g.guest.Out() && q.g.guest.who == Mount::Bracken && !q.g.meet.free);
		CHECK(q.Touch("snare-rope-3", Verb::Use)); q.Run(0.3f); CHECK(q.world.layers.test(static_cast<size_t>(Layer::SnareCut)));
		// The light, and what is left of the bowls.
		CHECK(q.Touch("beacon-fire", Verb::Use)); q.Run(0.3f); CHECK(q.world.layers.test(static_cast<size_t>(Layer::BeaconLit)));
		q.g.prog.elements = 0xff;
		{ const WorkMark m = q.Of("bowl-slag-right"); q.Stand(m.pos + YawDir(m.yaw) * 300.f, m.yaw + 180.f); q.Look(m.Heart()); q.Throw(Element::Fire); q.Run(4.5f); }
		CHECK(q.On("bowl-slag-right") && Work("gate-slag") == 1.f);
		// Once more, with everything done.
		const std::string late = q.g.SaveText();
		CHECK(q.g.LoadGame(empty, "", err) && q.g.LoadGame(late, "", err)); q.Run(0.3f);
		CHECK(q.On("t-bowl") && q.On("bowl-slag-right") && Work("gate-slag") == 1.f && Work("t-dam") == 1.f && q.world.layers.test(static_cast<size_t>(Layer::SnareCut)) && q.world.layers.test(static_cast<size_t>(Layer::BeaconLit)));
		CHECK(!q.g.prog.Has(Mount::Bracken) && !q.g.prog.Has(Mount::Rill));
		CHECK(q.g.SaveText() == late || q.g.prog.marks.size() == 4);
	}
}

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const auto Want = [what](const char* n) { return !std::strcmp(what, "all") || !std::strcmp(what, n); };
	Play r;
	if (Want("ice")) { Ice(r); }
	if (Want("stone")) { Stone(r); }
	if (Want("river")) { River(r); }
	if (Want("shy")) { Shy(r); }
	if (Want("hands")) { HandsOn(r); }
	if (Want("keep")) { Keep(r); }
	return Done("herd");
}
