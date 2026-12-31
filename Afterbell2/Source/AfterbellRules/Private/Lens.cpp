#include "ab/Lens.h"

namespace ab
{
void Lens::Snap(const Vec3& feet, float facing)
{
	yaw = facing; pitch = -8.f; height = Tune().camPivot; back = distance = Tune().camDistance; lead = {}; saddle = 0.f; aim = 0.f; ahead = wide = trauma = 0.f; manual = 9.f;
	pivot = feet + Vec3(0.f, 0.f, height);
	eye = pivot - Forward() * distance;
	fov = Tune().camVerticalFov;
}

float Lens::ShakeYaw() const { return trauma * trauma * 1.6f * std::sin(clock * 61.f); }
float Lens::ShakePitch() const { return trauma * trauma * 1.3f * std::sin(clock * 73.f + 1.f); }
float Lens::ShakeRoll() const { return trauma * trauma * 1.1f * std::sin(clock * 53.f + 2.f); }

void Lens::Tick(float dt, const LensInput& in, const IWorldProbe& probe, const ViewOptions& opt)
{
	const Tuning& T = Tune();
	clock += dt;
	trauma = std::max(0.f, trauma - dt * 1.9f);
	const bool touched = std::fabs(in.turn) + std::fabs(in.look) > 0.01f;
	manual = touched ? 0.f : manual + dt;
	yaw = Wrap180(yaw + in.turn);
	pitch = Clamp(pitch + in.look, -70.f, 62.f);

	const bool climbing = in.gait == Gait::Climb || in.gait == Gait::Ledge;
	const bool aerial = in.gait == Gait::Air || in.gait == Gait::Dash || in.gait == Gait::Cloud || in.gait == Gait::Hook || in.gait == Gait::Swing;
	const bool riding = in.gait == Gait::Ride;
	float want = T.camDistance + (riding ? 60.f + 80.f * in.pace : 0.f), wantPitch = pitch;
	Vec3 focus;
	if (riding) { focus = Flat(in.vel) * 0.045f + Vec3(0.f, 0.f, 62.f); }
	if (in.target)
	{
		// Frame both fighters: aim past the hero toward the foe, and step back for giants and long gaps.
		const Fighter& f = *in.target;
		const Vec3 to = f.pos - in.feet;
		const float gap = Len2D(to);
		focus = Flat(to) * Clamp(160.f / std::max(gap, 160.f), 0.f, 0.35f);
		if (f.giant) { want += Clamp((f.height - 200.f) * 0.62f + f.radius * 0.7f, 60.f, 420.f); }
		want += Clamp((gap - 500.f) * 0.10f, 0.f, 120.f);
		const float top = f.pos.z + f.height * (f.giant ? 0.62f : 0.55f) - (in.feet.z + T.camPivot);
		wantPitch = Clamp(std::atan2(top, std::max(gap, 220.f)) / kDeg * 0.55f - 9.f, -38.f, 24.f);
		if (manual > 0.35f && gap > 60.f)
		{
			const float off = Wrap180(DirYaw(to) - yaw);
			yaw = Wrap180(yaw + off * (1.f - std::exp(-5.5f * dt)));
			pitch = Damp(pitch, wantPitch, 4.5f, dt);
		}
	}
	else if (climbing && in.hasHold)
	{
		focus = Flat(in.hold - in.feet) * 0.35f + Vec3(0.f, 0.f, Clamp((in.hold.z - in.feet.z - 150.f) * 0.30f, 0.f, 90.f));
	}
	else if (aerial) { focus = Flat(in.vel) * 0.14f + Vec3(0.f, 0.f, Clamp(in.vel.z * 0.05f, -70.f, 30.f)); }
	if (in.crouched && !in.target) { focus.z -= 38.f; }
	lead = DampV(lead, focus, aerial ? 2.6f : 4.f, dt);

	// Stairs and small steps should not bounce the view, big falls must be followed at once.
	saddle = Damp(saddle, riding ? 1.f : 0.f, 4.f, dt);
	const Vec3 goal = in.feet + Vec3(0.f, 0.f, T.camPivot);
	const float dz = goal.z - pivot.z + lead.z, rate = std::fabs(dz) > 160.f ? 16.f : (in.grounded ? Lerp(7.f, 4.5f, saddle) : 11.f);
	// Over the shoulder: near, to one side of her head, and a little above it, so that she never hides what she aims at.
	aim = Damp(aim, in.aim, in.aim > aim ? 11.f : 7.f, dt);
	if (aim < 0.002f) { aim = 0.f; }
	shoulder = Damp(shoulder, in.left ? -1.f : 1.f, 9.f, dt);
	const Vec3 beside = YawRight(yaw) * (shoulder * aim * (riding ? 74.f : 58.f));
	const float stand = pivot.z;
	pivot = {goal.x + lead.x * (1.f - 0.8f * aim) + beside.x, goal.y + lead.y * (1.f - 0.8f * aim) + beside.y, Damp(stand, goal.z + lead.z + aim * (riding ? 24.f : 14.f), rate, dt)};
	// The pivot itself may not leave the room the hero is in.
	const Vec3 chest = in.feet + Vec3(0.f, 0.f, 120.f);
	const float room = probe.Reach(chest, pivot, 14.f);
	const Vec3 base = room < 1.f ? Mix(chest, pivot, room) : pivot;

	back = Damp(back, want, 3.f, dt);
	const Vec3 dir = Forward();
	const float far = Lerp(back, riding ? 235.f : 165.f, aim);
	const float open = probe.Reach(base, base - dir * far, 16.f) * far;
	distance = open < distance ? Damp(distance, open, 26.f, dt) : Damp(distance, open, Lerp(3.2f, 14.f, aim), dt);
	if (distance > open) { distance = std::max(open, distance - 2400.f * dt); }
	distance = std::max(distance, 40.f);
	eye = base - dir * distance;
	if (probe.Reach(base, eye, 12.f) < 1.f) { distance = std::max(40.f, open); eye = base - dir * distance; }

	const float speed = Smooth(620.f, 900.f, Len2D(in.vel)) * (in.sprinting || aerial ? 1.f : 0.5f);
	wide = Damp(wide, riding ? 9.f * in.pace * in.pace : speed * T.camSpeedFov, riding ? 2.f : 3.f, dt);
	// It closes in at once and lets go slowly.
	drawn = Damp(drawn, Smooth(0.f, 0.5f, in.still), in.still > 0.f ? 20.f : 6.f, dt);
	fov = (opt.fov + wide * (1.f - aim)) * Lerp(1.f, in.zoom, aim) * (1.f - 0.11f * drawn);
}

bool LockOn::Visible(const Fighter& f, const Vec3& eye, const IWorldProbe& probe)
{
	const Vec3 chest = f.pos + Vec3(0.f, 0.f, f.height * 0.7f);
	const RayHit h = probe.Ray(eye, chest);
	return !h.hit || h.dist > Dist(eye, chest) - f.radius - 30.f;
}

namespace
{
bool Fair(const Fighter& f) { return f.Alive() && f.act != Act::Dormant && !(f.hidden && f.reveal <= 0.f && !f.aware); }
float Side(const Fighter& f, const Lens& cam) { return Wrap180(DirYaw(f.pos - cam.eye) - cam.yaw); }
} // namespace

int LockOn::Best(const Duel& d, const Lens& cam, const IWorldProbe& probe) const
{
	int best = -1;
	float low = 1e9f;
	for (const Fighter& f : d.foes)
	{
		if (!Fair(f)) { continue; }
		const Vec3 to = f.pos + Vec3(0.f, 0.f, f.height * 0.6f) - cam.eye;
		const float dist = Len(to), side = std::fabs(Side(f, cam)), up = std::fabs(std::atan2(to.z, Len2D(to)) / kDeg - cam.pitch);
		if (dist > (f.IsBoss() ? 6000.f : 3200.f) || side > 48.f || up > 45.f || !Visible(f, cam.eye, probe)) { continue; }
		const float score = side * 1.6f + up * 0.6f + dist * 0.012f;
		if (score < low) { low = score; best = f.id; }
	}
	return best;
}
void LockOn::Toggle(const Duel& d, const Lens& cam, const IWorldProbe& probe)
{
	if (id >= 0) { Release(); return; }
	id = Best(d, cam, probe); lost = -1;
	hidden = 0.f;
}
void LockOn::Cycle(const Duel& d, const Lens& cam, const IWorldProbe& probe, int direction)
{
	const Fighter* now = d.Find(id);
	if (!now) { Toggle(d, cam, probe); return; }
	const float here = Side(*now, cam);
	int next = -1, wrap = -1;
	float near_ = 1e9f, edge = -1e9f;
	for (const Fighter& f : d.foes)
	{
		if (f.id == id || !Fair(f) || Dist(f.pos, cam.eye) > 4200.f || !Visible(f, cam.eye, probe)) { continue; }
		const float step = (Side(f, cam) - here) * static_cast<float>(direction);
		if (step > 0.f && step < near_) { near_ = step; next = f.id; }
		if (step <= 0.f && -step > edge) { edge = -step; wrap = f.id; }
	}
	if (next >= 0 || wrap >= 0) { id = next >= 0 ? next : wrap; hidden = 0.f; }
}
void LockOn::Tick(float dt, const Duel& d, const Lens& cam, const IWorldProbe& probe, const Vec3& hero)
{
	if (id < 0)
	{
		const Fighter* was = lost >= 0 ? d.Find(lost) : nullptr;
		if (!was || !was->Alive()) { lost = -1; }
		else if (Fair(*was)) { id = lost; lost = -1; hidden = 0.f; }
		return;
	}
	const Fighter* f = d.Find(id);
	if (!f || !f->Alive())
	{
		// Move on to the next threat rather than dropping the frame in the middle of a fight.
		id = d.InFight() ? Best(d, cam, probe) : -1;
		hidden = 0.f;
		return;
	}
	// The marker would give away where she hides.
	if (f->IsBoss() && f->hidden && !Fair(*f)) { lost = id; id = -1; hidden = 0.f; return; }
	if (Dist(f->pos, hero) > (f->IsBoss() ? 7000.f : 3800.f)) { Release(); return; }
	hidden = Visible(*f, cam.eye, probe) || Visible(*f, hero + Vec3(0.f, 0.f, 150.f), probe) ? 0.f : hidden + dt;
	if (hidden > 2.2f) { Release(); }
}
} // namespace ab
