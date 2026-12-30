#pragma once
#include "ab/Figure.h"
#include "ab/Game.h"
#include <memory>

namespace ab
{
/** Replaces a body's materials. Echo is Ren's cyan double, Gold a cracked bell, Violet a dream copy, Pale a wandering spirit. */
enum class Veil : uint8_t { None, Echo, Gold, Violet, Pale, Count };

/** One jointed character that should be on screen. */
struct Body
{
	int key = 0;
	Look look = Look::Ren;
	Gear main = Gear::None, off = Gear::None;
	Veil veil = Veil::None;
	float fade = 1.f;                // 0 gone, 1 solid
	bool shadow = true, halo = false; // halo hangs from the back joint
	float awake = 0.f;
	Animator anim;
	PoseInput pose;
	std::unique_ptr<HorseRig> steed; // a mount's own skeleton
	Ribbon rein[2];                  // left and right, from the bit to the rider's hands
	// Bookkeeping.
	bool seen = false, fresh = true;
	float left = 1e9f;               // seconds a ghost still lives
	Vec3 last;
	Move ghost;
};
/** One rigid model that the rules create or move at run time. */
struct Model
{
	int key = 0;
	bool gear = false;
	int mesh = 0;                    // Piece or Gear
	Vec3 pos;
	Rot rot;
	Vec3 scale{1.f, 1.f, 1.f};
	Veil veil = Veil::None;
};

/** Decides which characters and loose models are visible, and poses them. The host only mirrors these lists. */
class AFTERBELLRULES_API Cast
{
public:
	// One line each: the Windows compiler refuses a list of these in an exported class.
	static constexpr int kHeroKey = 1;
	static constexpr int kSisterKey = 2;
	static constexpr int kSteedKey = 3;
	static constexpr int kFoeKey = 1000;
	static constexpr int kThingKey = 100000;
	static constexpr int kGhostKey = 1000000;
	static constexpr float kFar = 9000.f;
	static constexpr int kMostThings = 40;
	std::vector<std::unique_ptr<Body>> bodies;
	std::vector<Model> models;
	/** Hooves that came down in the last Tick. */
	struct Hoof { Vec3 pos; float force; float speed; bool wet; };
	std::vector<Hoof> hooves;

	Cast() = default;
	Cast(const Cast&) = delete;
	Cast& operator=(const Cast&) = delete;
	void Clear() { bodies.clear(); models.clear(); hooves.clear(); ghosts = 0; }
	/** Call after Game::Tick with that frame's events still in place. */
	void Tick(float dt, const Game& g);
	const Body* Find(int key) const;
	/** Two-sided cloth triangles for a scarf, in world space. */
	static void Cloth(const Ribbon& r, MeshPart& out);

private:
	Body& Take(int key, Look look);
	void Ghost(const Game& g, const Event& e);
	// CastStory.cpp: what the longer steps of a quest put into the world
	void Story(float dt, const Game& g);
	void Item(int key, const std::string& look, const Vec3& at, float yaw);
	int ghosts = 0;
	float vane = 0.f, stream = 0.f;      // the flags follow the wind a little late
	std::vector<float> spun;             // how far the wheels of FolkBook have turned
};
} // namespace ab
