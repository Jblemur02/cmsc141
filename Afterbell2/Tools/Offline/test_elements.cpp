// The four elements of the first shore: what each does to a foe, what it does not do, and how it is woken and kept.
#include "rig.h"
#include <set>
using namespace ab;

static std::string gJson;
static void Init(Bench& b)
{
	std::string err;
	b.graph.Load(gJson, err);
	b.book.Bind(&b.graph);
	b.d.Reset(3);
	b.d.Bind(&b.book, &b.world);
	b.d.Rest();
	b.in.lock = -1;
}
static void Cast(Bench& b, Element e) { b.d.hero.element = e; b.in.cast = true; b.Tick(); b.in.cast = false; }

static void Lightning()
{
	{
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Watchman, {900.f, 0.f, 0.f}, 180.f, -1), other = b.d.AddFoe(Foe::Watchman, {900.f, 300.f, 0.f}, 180.f, -1);
		const float hp = b.d.Find(id)->hp;
		b.in.aimYaw = 0.f;
		Cast(b, Element::Lightning); b.Run(0.1f);
		CHECK(b.seen[Ev::Cast] == 1); CHECKM(b.seen[Ev::Bolt] == 1, "%d bolts on a dry foe", b.seen[Ev::Bolt]);
		CHECK(b.d.Find(id)->hp < hp && b.d.Find(id)->act == Act::Stagger); CHECK(b.d.Find(other)->hp >= hp);
		CHECK(b.d.hero.infuse > 5.f && b.d.hero.infused == Element::Lightning);
		// Straight away again: refused, and it says for how long. Another element is ready all the same.
		Cast(b, Element::Lightning); CHECK(b.seen[Ev::Cast] == 1 && b.seen[Ev::Deny] >= 1);
		b.Run(0.6f); Cast(b, Element::Fire); b.Run(0.1f); CHECK(b.seen[Ev::Cast] == 2 && b.d.hero.infused == Element::Fire);
		b.d.foes.clear(); b.Run(5.6f); Cast(b, Element::Lightning); b.Run(0.1f); CHECK(b.seen[Ev::Cast] == 3);
	}
	{
		// Rain: the bolt leaps to two more, each of them once, never to one behind a wall or too far off.
		Bench b; Init(b); b.d.raining = true;
		b.d.AddFoe(Foe::Watchman, {700.f, 0.f, 0.f}, 180.f, -1);
		const int l = b.d.AddFoe(Foe::Watchman, {760.f, 340.f, 0.f}, 180.f, -1), k = b.d.AddFoe(Foe::Watchman, {760.f, -340.f, 0.f}, 180.f, -1), far_ = b.d.AddFoe(Foe::Watchman, {760.f, 1900.f, 0.f}, 180.f, -1);
		const float hp = b.d.Find(l)->hp;
		Cast(b, Element::Lightning); b.Run(0.1f);
		CHECKM(b.seen[Ev::Bolt] == 3, "%d bolts in the rain", b.seen[Ev::Bolt]);
		CHECK(b.d.Find(l)->hp < hp && b.d.Find(k)->hp < hp); CHECK(b.d.Find(far_)->hp >= hp);
		std::multiset<int> hit; for (const Event& e : b.log) { if (e.type == Ev::Bolt) { hit.insert(e.b); } }
		for (const int id : hit) { CHECK(hit.count(id) == 1); }
	}
	{
		Bench b; Init(b); b.d.raining = true; b.world.walls.push_back({{730.f, 170.f, 0.f}, 60.f});
		b.d.AddFoe(Foe::Watchman, {700.f, 0.f, 0.f}, 180.f, -1);
		const int l = b.d.AddFoe(Foe::Watchman, {760.f, 340.f, 0.f}, 180.f, -1);
		const float hp = b.d.Find(l)->hp;
		Cast(b, Element::Lightning); b.Run(0.05f); CHECKM(b.d.Find(l)->hp >= hp, "the arc went through a wall");
	}
	{
		// Nobody there: it still strikes what the reticle rests on.
		Bench b; Init(b); b.in.aimPoint = {500.f, 0.f, 0.f}; Cast(b, Element::Lightning); b.Run(0.05f); CHECK(b.seen[Ev::Bolt] == 1);
	}
}

static void Others()
{
	{
		// Burning, then a heavy blow: the flame bursts onto whoever stands near.
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Bulwark, {260.f, 0.f, 0.f}, 180.f, -1), near_ = b.d.AddFoe(Foe::Bulwark, {300.f, 190.f, 0.f}, 180.f, -1);
		Cast(b, Element::Fire); b.Run(0.05f);
		CHECK(b.d.Find(id)->burn > 3.f);
		b.d.Find(near_)->burn = 0.f;
		const float hp = b.d.Find(near_)->hp, own = b.d.Find(id)->hp;
		b.Run(0.7f); CHECKM(b.d.Find(id)->hp < own, "fire does not burn on");
		for (int i = 0; i < 200 && b.seen[Ev::Burst] == 0; ++i) { b.d.hero.hp = 100.f; b.in.lock = id; b.in.heavy = i % 30 == 0; b.Tick(); }
		CHECKM(b.seen[Ev::Burst] >= 1, "a heavy cut on a burning foe did not burst"); CHECK(b.d.Find(near_)->hp < hp || b.d.Find(near_)->act == Act::Dead);
	}
	{
		// Cold slows an ordinary foe on its way over.
		float gone[2] = {};
		for (int cold = 0; cold < 2; ++cold)
		{
			Bench b; Init(b);
			const int id = b.d.AddFoe(Foe::Watchman, {500.f, 0.f, 0.f}, 180.f, -1);
			b.d.Find(id)->aware = true; b.d.Find(id)->pos.x = 1100.f;
			if (cold) { b.d.Find(id)->chill = 5.f; }
			b.Run(1.2f);
			gone[cold] = 1100.f - b.d.Find(id)->pos.x;
		}
		std::printf("  a guard covers %.0f cm, chilled %.0f\n", static_cast<double>(gone[0]), static_cast<double>(gone[1]));
		CHECK(gone[1] < gone[0] * 0.75f);
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Watchman, {300.f, 0.f, 0.f}, 180.f, -1);
		Cast(b, Element::Frost); b.Run(0.05f); CHECK(b.d.Find(id)->chill > 3.f && b.d.Find(id)->Alive());
	}
	{
		// Wind sends an arrow home.
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Slinger, {1300.f, 0.f, 0.f}, 180.f, -1);
		b.d.Find(id)->aware = true;
		for (int i = 0; i < 900 && b.d.shots.empty(); ++i) { b.d.hero.hp = 100.f; b.Tick(); }
		CHECK(!b.d.shots.empty());
		for (int i = 0; i < 200 && !b.d.shots.empty() && Dist(b.d.shots[0].pos, b.d.hero.pos) > 600.f; ++i) { b.Tick(); }
		CHECK(b.d.shots.empty() || !b.d.shots[0].hero);
		const Vec3 to = b.d.Find(id)->pos - b.d.hero.pos;
		b.in.aimYaw = DirYaw(to);
		Cast(b, Element::Wind);
		CHECKM(!b.d.shots.empty() && b.d.shots[0].hero, "the arrow flies on");
	}
	{
		// Light foes are thrown back by a gale.
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Watchman, {300.f, 0.f, 0.f}, 180.f, -1);
		Cast(b, Element::Wind); b.Run(0.5f); CHECKM(b.d.Find(id)->pos.x > 360.f, "pushed to %.0f", static_cast<double>(b.d.Find(id)->pos.x));
	}
}

/** A guardian loses posture to the elements, and is never held still by them. */
static void Guardians()
{
	Bench b; Init(b); b.d.raining = true;
	b.d.StartBoss(Boss::Bellkeeper, {700.f, 0.f, 0.f}, 180.f, {}, 1500.f, false);
	b.Run(3.f);
	Fighter* f = b.d.Find(b.d.boss.fighter);
	CHECK(f != nullptr);
	if (!f) { return; }
	int stunned = 0, casts = 0;
	for (int i = 0; i < 60 * 40; ++i)
	{
		f = b.d.Find(b.d.boss.fighter);
		if (!f || !f->Alive()) { break; }
		b.d.hero.hp = 100.f; b.d.hero.invuln = 1.f; f->hp = f->maxHp;
		b.in.lock = f->id; b.in.aimYaw = DirYaw(f->pos - b.d.hero.pos);
		if (i % 20 == 0) { b.d.hero.element = static_cast<Element>((i / 20) % 4); b.in.cast = true; }
		const Act was = f->act;
		const int before = b.seen[Ev::Cast];
		b.Tick(); b.in.cast = false;
		casts += b.seen[Ev::Cast] - before;
		f = b.d.Find(b.d.boss.fighter);
		if (f && f->act == Act::Stagger && was != Act::Stagger) { ++stunned; }
	}
	std::printf("  %d casts on the Bellkeeper, staggered %d times, posture broken %d times\n", casts, stunned, b.seen[Ev::GuardBreak]);
	CHECK(casts >= 20 && stunned == 0); CHECK(b.seen[Ev::GuardBreak] <= 6);
}

static void Waking()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.g.view = {};
	Progress& p = r.g.prog;
	CHECK(p.Has(Element::Lightning) && !p.Has(Element::Fire) && !p.Has(Element::Frost) && !p.Has(Element::Wind));
	// A sleeping element cannot be chosen, and the wheel says where it waits.
	Pad w; w.wheel = 1; w.pointX = 130.f; w.pointY = 130.f; r.Tick(w); CHECK(r.g.wheel == 1 && r.g.wheelPick == 1); r.Tick();
	CHECK(p.element == Element::Lightning && r.Said(NoteKind::Denied, "still sleeps") == 1);
	CHECK(r.world.layers.test(static_cast<size_t>(Layer::BrazierCold)) && !r.world.layers.test(static_cast<size_t>(Layer::BrazierLit)));
	static const struct { const char* id; Element e; } at[3] = {{"source-fire", Element::Fire}, {"source-frost", Element::Frost}, {"source-wind", Element::Wind}};
	for (const auto& s : at)
	{
		CHECKM(r.Touch(s.id, Verb::Wake), "cannot wake %s", s.id); r.Run(0.3f);
		CHECKM(p.Has(s.e) && p.element == s.e && r.g.duel.hero.element == s.e, "%s did not take", s.id);
	}
	CHECK(!r.world.layers.test(static_cast<size_t>(Layer::BrazierCold)) && r.world.layers.test(static_cast<size_t>(Layer::BrazierLit)));
	// Now the wheel chooses, and the choice is saved with the rest.
	Pad f; f.wheel = 1; f.pointX = 130.f; f.pointY = 130.f; r.Tick(f); r.Tick(); CHECK(p.element == Element::Fire);
	p.used[0] = 7;
	const std::string t = r.g.SaveText();
	std::string e;
	CHECK(r.g.LoadGame(t, "", e)); r.Run(0.2f);
	CHECK(p.element == Element::Fire && p.Has(Element::Wind) && p.used[0] == 7 && r.g.duel.hero.element == Element::Fire);
	CHECK(r.world.layers.test(static_cast<size_t>(Layer::BrazierLit)));
	// A gust in the air lifts once per landing.
	r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(0.5f); r.Clear(60.f);
	p.element = Element::Wind; r.g.duel.hero.element = Element::Wind;
	const auto Leap = [&](int casts)
	{
		r.Run(0.5f); for (float& c : r.g.duel.hero.elementCool) { c = 0.f; }
		const float z0 = r.g.stride.pos.z;
		Pad j; j.jump = j.jumpHeld = true; r.Tick(j); j.jump = false;
		float top = 0.f;
		for (int i = 0; i < 150; ++i) { Pad q; q.cast = casts > 0 && i == 22; if (casts > 1 && i == 45) { r.g.duel.hero.elementCool[3] = 0.f; q.cast = true; } r.Tick(q); top = std::max(top, r.g.stride.pos.z - z0); if (i > 6 && r.g.stride.grounded) { break; } }
		return top;
	};
	const float plain = Leap(0), gust = Leap(1), twice = Leap(2);
	std::printf("  a jump rises %.0f cm, with a gust %.0f, with two %.0f\n", static_cast<double>(plain), static_cast<double>(gust), static_cast<double>(twice));
	CHECK(gust > plain + 90.f); CHECK(twice < gust + 30.f);
}

int main()
{
	gJson = ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	Lightning(); Others(); Guardians(); Waking();
	return Done("elements");
}
