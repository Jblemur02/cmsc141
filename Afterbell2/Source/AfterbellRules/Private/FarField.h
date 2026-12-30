#pragma once
#include "FarLand.h"
#include "Sites.h"
#include "ab/FarPlan.h"
#include <functional>

namespace ab
{
/** Lays out one far region. Metres go in, like in Layout.cpp. It remembers what already stands, so later things keep their distance. */
struct FarField
{
	struct Ring { float x, y, r; };
	struct Plan { float x, y, yaw, hx, hy; };
	/** What a row may put next: a piece, half its depth and half its front, and its size. */
	struct House { Piece piece; float hx, hy, size; };

	World& w;
	Region region;
	Rng rng;
	std::vector<Ring> keep;          // stays clear of buildings and trees
	std::vector<Plan> built;
	int shrines = 0;
	const char* tag;                 // names the hidden shrines of the region
	float steep = 1.3f, settle = 0.22f; // how uneven a building plot may be, and how level the ground must be where a front begins, in metres

	FarField(World& world, Region r, uint32_t seed, const char* word);

	/** Street, road, lane or yard. */
	bool Laid(float x, float y) const;
	/** How uneven the ground is under a rectangle, in metres. `top` receives the highest corner. */
	static float Rough(float x, float y, float yaw, float hx, float hy, float* top = nullptr);
	/** The evenest spot for a small thing within `r` metres, between two heights. */
	static Vec2 Even(float x, float y, float r, float lo, float hi);
	/** Whether a rectangle is free of streets, water, kept ground and everything that stands. */
	bool Fits(float x, float y, float yaw, float hx, float hy, float gap = 0.6f) const;
	/** Clear of kept ground and buildings by `gap`, dry, and not on a road. For trees and stones. */
	bool Wild(float x, float y, float gap) const;
	void Keep(float x, float y, float r) { keep.push_back({x, y, r}); }

	int Put(Piece p, float x, float y, float yaw = 0.f, float lift = 0.f, float size = 1.f) { return w.Put(p, x, y, yaw, lift, {size, size, size}); }
	/** Puts a building and remembers its ground. The origin goes to the highest corner's level when the ground slopes. */
	int Raise(Piece p, float x, float y, float yaw, float hx, float hy, float size = 1.f);
	/** Houses along one side of a street from `a` to `b`, fronts to the street. `side` +1 is the right hand. Returns how many stand. */
	int Row(const Vec2& a, const Vec2& b, float side, float from, float gap, const std::function<House(Rng&)>& pick);
	/** Growth over a rectangle: one try in every square of `apart` metres, where a slow noise lies above `thin`. */
	void Grow(float x0, float x1, float y0, float y1, float apart, float thin, uint32_t seed, const std::function<bool(float, float, float)>& at);
	/** Nearest road point, for turning a front towards it. */
	float ToRoad(float x, float y) const;

	// Points of interest -------------------------------------------------------------------------------------------
	static const FarPlot& PlotAt(const char* id);
	void Travel(const char* id, const char* name, const char* plot);
	void Bell(const char* id, const char* name, const char* plot);
	void Look(const char* id, const char* name, const Vec3& at, bool platform = true);
	void Hidden(const Vec3& at, const char* where);
	void Folk(const char* const (&names)[3], const float (&way)[8][4]);
	void Discovery(const char* id, const char* name, const Vec3& at, const char* text) { w.AddThing(ThingKind::Discovery, id, name, region, at, 0.f, text); }
	void Trial(const char* id, const char* name, float x, float y, const char* rule);
	void Herbs(float x, float y) { w.AddThing(ThingKind::Supply, "supply-" + std::to_string(w.things.size()), "Healing herbs", region, OnLand(x, y)); }
	void Fight(const char* id, const char* name, const Vec3& at, std::vector<Foe> foes, float radius = 14.f, bool rescue = false, std::vector<Vec3> path = {}) { w.encounters.push_back({id, name, region, at, radius * kM, std::move(foes), std::move(path), rescue}); }
	Vec3 Above(int item, float dx, float dy, float dz) const { const Placement& p = w.items[static_cast<size_t>(item)]; return p.pos + YawDir(p.yaw) * (dx * kM * p.scale.x) + YawRight(p.yaw) * (dy * kM * p.scale.y) + Vec3(0.f, 0.f, dz * kM * p.scale.z); }
};

/** Puts one garrison together. Offsets are metres in its own frame: forward, towards the road it guards, then right. */
struct FarCamp
{
	FarField& f;
	const SiteSpot& spot;
	Outpost o;
	float yaw = 0.f;
	Foe plain = Foe::Watchman, heavy = Foe::Halberdier, far = Foe::Slinger, odd = Foe::Watchman;

	FarCamp(FarField& field, const char* id);

	Vec3 At(float fw, float r, float lift = 0.f) const { const Vec3 p = YawDir(yaw) * fw + YawRight(yaw) * r; return OnLand(spot.x + p.x, spot.y + p.y, lift); }
	int Put(Piece p, float fw, float r, float turn = 0.f, float lift = 0.f, const Vec3& size = {1.f, 1.f, 1.f}) { const Vec3 a = At(fw, r); return f.w.Put(p, a.x / kM, a.y / kM, Wrap180(yaw + turn), lift, size); }
	/** Pieces that run along their own right side, end to end. */
	void Line(Piece p, const Vec2& a, const Vec2& b, float step);
	void Man(Foe foe, Role role, const Vec3& post, float faces, std::vector<Vec3> beat = {}) { o.guards.push_back({foe, role, post, Wrap180(yaw + faces), std::move(beat)}); }
	void Stand(Foe foe, float fw, float r, float faces, Role role = Role::Watch) { Man(foe, role, At(fw, r), faces); }
	void Walk(Foe foe, std::initializer_list<Vec2> way, Role role = Role::Watch, float aside = 0.f);
	/** Two men side by side. */
	void Pair(Foe a, Foe b, std::initializer_list<Vec2> way) { Walk(a, way); Walk(b, way, Role::Watch, 1.3f); }
	void Lead(std::initializer_list<Vec2> way) { Walk(Foe::Halberdier, way, Role::Captain); }
	/** An archer on something that is `up` metres over the ground there. */
	void Archer(float fw, float r, float up, float faces) { Man(far, Role::Archer, At(fw, r) + Vec3(0.f, 0.f, up * kM), faces); }
	void Tower(float fw, float r, float turn) { Put(Piece::WatchTower, fw, r, turn); Archer(fw, r, 7.15f, 0.f); }
	/** The strong room with its chest and two guards at the door. */
	void Store(float fw, float r, float turn, Foe a, Foe b);
	/** The chest alone, where it stands on its own. */
	void Strongbox(const Vec3& at, float turn) { o.chest = at; o.chestYaw = Wrap180(yaw + turn); f.w.PutAt(Piece::Chest, at, o.chestYaw); }
	/** The alarm, and the man who runs for it. */
	void Alarm(float fw, float r, float runF, float runR, float turn = 0.f);
	void Hide(std::initializer_list<Vec2> beds) { float t = 0.f; for (const Vec2& p : beds) { Put(Piece::Reeds, p.x, p.y, t += 77.f); } }
	void Crates(std::initializer_list<Vec3> v) { for (const Vec3& p : v) { Put(Piece::CrateStack, p.x, p.y, p.z); } }
	void Lights(std::initializer_list<Vec2> v) { for (const Vec2& p : v) { Put(Piece::Torch, p.x, p.y); } }
	void Banner(float fw, float r) { o.banner = At(fw, r); o.bannerYaw = yaw; }
	void Stall(float fw, float r, float turn = 0.f) { o.stand = At(fw, r); o.standYaw = Wrap180(yaw + turn); }
	/** People who come once it is free, the way help comes, and the end of it. `guest` is where the traveller stands. */
	void Done(const char* trader, const Vec2& smithAt, const char* smith, const Vec2& guest, const char* said, std::initializer_list<Vec2> gate);
};
} // namespace ab
