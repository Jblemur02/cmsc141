#pragma once
#include "ab/World.h"
#include <set>
#include <string>

namespace ab
{
/** Who travels together. New kinds are added before Count. */
enum class Band : uint8_t { Patrol, Scouts, Courier, Archers, Escort, Guns, Ambush, Pack, Wisps, Hunter, Relief, Merchant, Caravan, Traveller, Walkers, Wounded, Count };
constexpr int kBands = static_cast<int>(Band::Count);
struct BandDef
{
	const char* id;
	const char* name;                    // as a passer-by would say it
	const char* errand;                  // what they are out for
	float pace;                          // cm per second on the road
	bool foes, beasts, light;            // hostile, not people, and whether one of them carries a lantern after dark
};
AFTERBELLRULES_API const BandDef& GetBand(Band b);

enum class Duty : uint8_t { Walk, Halt, Seek, Search, Gone };
struct Member
{
	Foe foe = Foe::Watchman;
	Role role = Role::None;
	int look = 0;                        // outfit of someone peaceful
	bool alive = true, away = false;     // away: gone ahead with a message, or home for the night
	bool rider = false;
	int fighter = -1;                    // while it is out
};

/** One group on the roads. It is only a few numbers until Ren comes near. */
struct Party
{
	std::string id;                      // never changes, whoever travels under it tonight
	Band band = Band::Patrol;
	Region region = Region::Crownreach;
	int camp = -1, lane = -1, turn = -1;  // turn: which deal it belongs to
	bool extra = false;                  // the second patrol of a camp, gone once the camp is free
	bool on = false;                     // travels tonight
	std::vector<Member> men;
	Duty duty = Duty::Walk;
	float at = 0.f, wait = 0.f;
	int way = 1;
	size_t hint = 0;                     // last point of the way that was used
	std::vector<Vec3> trail;             // replaces the lane while they are sent somewhere
	std::vector<float> trailAt;
	Vec3 pos, seen;                      // where they are, and where they were told to look
	float yaw = 0.f;
	bool out = false, shy = false;       // out: bodies in the world. shy: missed the moment to appear
	bool sent = false;                   // somebody already ran for help
	uint32_t told = 0u;                  // the signs of their coming that were given
	float held = 0.f, spent = 0.f;       // seconds they still wait out of sight, and seconds spent in the world
	float alarm = 0.f, gap = 1e9f;       // seconds since one of them saw her, and how far away she was a moment ago
	bool led = false;                    // something drew them off their way
	/** Those who can still fight, or everyone who still walks. */
	int Alive(bool foes) const { int n = 0; for (const Member& m : men) { n += m.alive && !m.away && (!foes || m.foe != Foe::Count) ? 1 : 0; } return n; }
};

/** Someone carrying a warning, or only his own skin, to an outpost. */
struct Errand
{
	int party = -1, man = 0, camp = -1;
	std::vector<Vec3> way;
	std::vector<float> at;
	float s = 0.f, pace = 400.f;
	size_t hint = 0;
	Vec3 pos, seen;                      // where he is, and where he saw her
	bool help = true;                    // asks for men. A straggler does not
	int fighter = -1;
	bool shy = false;
	float Left() const { return at.empty() ? 0.f : at.back() - s; }
};

/** The named hunter of a region. */
AFTERBELLRULES_API const char* HunterOf(Region r);

/** The living roads: every way, and everyone on it. Costs next to nothing for the ones that are far away. */
class AFTERBELLRULES_API Traffic
{
public:
	/** A way that somebody walks: a stretch of road, or a line over open land. Every step of it was checked. */
	struct Lane
	{
		std::string id;
		Region region = Region::Crownreach;
		int camp = -1;                       // the outpost whose people use it
		bool ridge = false, loop = false;    // over land, and round a den
		std::vector<Vec3> way;
		std::vector<float> at;               // distance from the start, one for each point
		float Length() const { return at.empty() ? 0.f : at.back(); }
	};
	std::vector<Lane> lanes;
	std::vector<Party> parties;
	std::vector<Errand> errands;
	std::vector<float> alert;            // seconds each outpost still stands to arms
	struct Rest { Vec3 pos; float radius; };
	std::vector<Rest> rests;             // nobody hostile appears or walks here
	struct Clue { std::string id; Region region; int kind; Vec3 pos; float yaw; };   // kind 0 note, 1 claw marks, 2 tracks
	std::vector<Clue> clues;             // three for each named hunter
	std::vector<Vec3> graves;            // marked by a few stones, where spirits have no shrine
	/** A bare hook beside a road, and the locked box at its foot. Somebody who knows how can hang a light there, and whoever is rescued nearby comes to it. */
	struct Haven { std::string id; Region region = Region::Crownreach; Vec3 pos, box; float yaw = 0.f; };
	std::vector<Haven> havens;
	struct Call { int lane = -1; float at = 0.f; bool stone = false; };   // stone: there is something near to hide behind
	std::vector<std::vector<Call>> calls;   // for each region, the places where somebody hurt may be found
	int night = 0;

	/** Chooses every way from the roads, outposts, shrines and the land itself, so a new region needs no hand work. */
	void Plan(const World& w);
	/** Who is out tonight. Groups that are out in the world are left alone. */
	void Deal(int forNight, const std::set<std::string>& freed, const std::set<std::string>& hunted, const std::set<std::string>& rescued);
	/** Moves everyone who is not in the world. */
	void Tick(float dt);
	/** One group a little further along its way, with a rest at the end of it. */
	void Step(Party& p, float dt);
	/** A camp changed hands: its second patrol goes home for good and merchants dare to come. */
	void Free(int camp, const std::set<std::string>& freed, const std::set<std::string>& hunted, const std::set<std::string>& rescued);
	/** The nearest place on its way to a point, for a group that was led off it. */
	float Nearest(const Party& p, const Vec3& to) const;
	/** Puts a group back as it set out on an earlier night, from the names in a save. */
	void Recall(size_t party, const std::string& band, const std::string& lane, int turn);
	/** Sends a camp's search party to a place. False when it is already out or there is no way. */
	bool Relieve(int camp, const Vec3& to, int turn = -1);
	/** The way home for one of a group: back along its own way first when that leads over open land. */
	bool Homeward(const Party& p, const Vec3& from, int camp, std::vector<Vec3>& out) const;
	/** Errands that reached their outpost in the last Tick. */
	std::vector<Errand> arrived;

	Vec3 Spot(const Party& p, float at, Vec3* dir = nullptr) const;
	float Length(const Party& p) const { return p.trail.empty() ? p.lane < 0 ? 0.f : lanes[static_cast<size_t>(p.lane)].Length() : p.trailAt.back(); }
	int Find(const std::string& id) const;
	/** The way along the roads from a place to an outpost, or back. False when there is none. */
	bool WayTo(const Vec3& from, int camp, std::vector<Vec3>& out) const;
	/** The way along the roads to any place, and over the land where no road goes. Returns how long it is, or 0 when there is none. */
	float WayOver(const Vec3& from, const Vec3& to, std::vector<Vec3>& out) const;
	/** The nearest outpost by road that still has a garrison, or -1. */
	int NearestCamp(const Vec3& from, const std::set<std::string>& freed, float* gap = nullptr) const;
	bool InRest(const Vec3& p, float more = 0.f) const;
	/** A region that is only a name on the map so far has nobody on its roads. */
	static bool Settled(const World& w, Region r);
	/** Puts someone on a way, and measures it. */
	static void Measure(const std::vector<Vec3>& way, std::vector<float>& at);
	static Vec3 Along(const std::vector<Vec3>& way, const std::vector<float>& at, float s, size_t& hint, Vec3* dir = nullptr);
	/** True when a person can walk straight from a to b on dry, gentle ground with nothing in the way. */
	static bool Walkable(const World& w, const Vec3& a, const Vec3& b);
	/** Finds feet for a person near p. False when nobody could stand there. */
	static bool Stand(const World& w, Vec3& p);
	/** A path through streets and yards for a short walk. */
	static bool Thread(const World& w, const Vec3& from, const Vec3& to, float cell, std::vector<Vec3>& out);

private:
	struct Link { int to; float len; };
	std::vector<Vec3> knots;             // the walkable road network
	std::vector<std::vector<Link>> links;
	std::vector<int> gates;              // knot nearest each outpost's turning
	const World* world = nullptr;
	int Knot(const Vec3& p) const;
	bool Route(const Vec3& from, int to, std::vector<Vec3>& out) const;
	// RoadsHaven.cpp
	void PlanHavens(const World& w);
	void Waylay(Party& p, Rng& dice) const;
	void Survey(const World& w);
	bool Ridge(const World& w, const Vec3& from, const Vec3& home, float skip, uint32_t dice, std::vector<Vec3>& out) const;
	bool Loop(const World& w, const Vec3& centre, float radius, std::vector<Vec3>& out) const;
	bool Wild(const World& w, const Vec3& p, float room) const;
	int AddLane(const std::string& id, Region r, int camp, bool ridge, bool loop, std::vector<Vec3> way);
	void Fill(Party& p, Band b, Rng& dice);
	float HeadOn(const std::vector<Vec3>& way, const Vec3& p) const;
};
} // namespace ab
