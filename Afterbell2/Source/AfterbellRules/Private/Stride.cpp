#include "ab/Stride.h"
#include "ab/Horse.h"

namespace ab
{
namespace
{
constexpr float kRadius = 34.f;
constexpr float kHang = 192.f;       // hands above feet while hanging
constexpr float kWallGap = 40.f;     // feet to wall while attached
}
const char* GaitName(Gait g)
{
	static const char* names[] = {"Ground", "Air", "Slide", "Roll", "Vault", "Climb", "Ledge", "Mantle", "WallRun", "Swing", "Dash", "Cloud", "Hook", "Swim", "Ride"};
	return names[static_cast<int>(g)];
}

void Stride::Reset(const Vec3& at, float facing)
{
	pos = at; vel = {}; yaw = facing; grounded = true; height = 180.f; grip = 1.f; landDamage = 0.f;
	dashed = clouded = cornered = false;
	kicks = 0; jumpT = offT = rollT = 9.f; noGrab = 0.f; fallV = 0.f; wallT = Tune().wallRunSeconds; lastWall = {};
	Enter(Gait::Ground);
}

/** Finds a standable top edge behind a wall. `at` is the feet, `into` points at the wall. */
bool Stride::FindTop(const Vec3& at, const Vec3& into, float lo, float hi, Vec3& edge) const
{
	for (const float deep : {kRadius + 22.f, kRadius + 44.f})
	{
		const Vec3 q = at + into * deep;
		const RayHit d = probe->Ray({q.x, q.y, at.z + hi}, {q.x, q.y, at.z + lo});
		if (!d.hit || d.normal.z < 0.62f || (d.tags & ST_Wire)) { continue; }
		// The hands need open air above the edge.
		if (probe->Ray({at.x, at.y, d.pos.z + 14.f}, {q.x, q.y, d.pos.z + 14.f}).hit) { continue; }
		edge = d.pos;
		return true;
	}
	return false;
}

void Stride::Warp(const Vec3& target, float arc, float seconds, Gait g)
{
	from = pos; to = target; arcH = arc; exitSpeed = Len2D(vel); ends = Ends::Ground;
	Enter(g, seconds);
}

bool Stride::TryVault(const StrideInput& in, const Vec3& dir)
{
	const RayHit low = probe->Ray(pos + Vec3(0.f, 0.f, 46.f), pos + Vec3(0.f, 0.f, 46.f) + dir * (70.f + Len2D(vel) * 0.10f));
	if (!low.hit || std::fabs(low.normal.z) > 0.5f || Dot(low.normal, dir) > -0.5f) { return false; }
	if (probe->Ray(pos + Vec3(0.f, 0.f, 150.f), pos + Vec3(0.f, 0.f, 150.f) + dir * (low.dist + 60.f)).hit) { return false; }
	const Vec3 over = low.pos + dir * 24.f;
	const RayHit top = probe->Ray({over.x, over.y, pos.z + 150.f}, {over.x, over.y, pos.z + 36.f});
	if (!top.hit || top.normal.z < 0.6f) { return false; }
	const float rise = top.pos.z - pos.z;
	if (rise < 38.f) { return false; }
	// Clear it entirely when the reachOut side is open, otherwise finish on top.
	const Vec3 reachOut = low.pos + dir * 190.f;
	const float ground = probe->Ground({reachOut.x, reachOut.y, top.pos.z + 60.f}, 420.f);
	wall = low.normal;
	ledge = top.pos;
	if (ground > -1e8f && ground < top.pos.z - 30.f && probe->Free({reachOut.x, reachOut.y, std::max(ground, pos.z) + 6.f}, kRadius, 150.f) && !probe->Ray({over.x, over.y, top.pos.z + 40.f}, {reachOut.x, reachOut.y, top.pos.z + 40.f}).hit)
	{
		Warp({reachOut.x, reachOut.y, std::max(ground, pos.z) + 4.f}, rise + 18.f, Clamp(200.f / std::max(Len2D(vel), 420.f), 0.24f, 0.44f), Gait::Vault);
	}
	else if (probe->Free({over.x + dir.x * 26.f, over.y + dir.y * 26.f, top.pos.z + 4.f}, kRadius - 6.f, 170.f)) { Warp({over.x + dir.x * 26.f, over.y + dir.y * 26.f, top.pos.z + 3.f}, 22.f, 0.26f, Gait::Vault); }
	else { return false; }
	springy = in.jump || jumpT < Tune().jumpBuffer;
	Emit(Step::Vault, rise);
	return true;
}

bool Stride::TryLedge(const Vec3& dir, float extra)
{
	if (noGrab > 0.f) { return false; }
	for (const float h : {150.f, 110.f, 186.f})
	{
		const Vec3 a = pos + Vec3(0.f, 0.f, h);
		const RayHit w = probe->Ray(a, a + dir * (kRadius + 40.f + extra));
		if (!w.hit || std::fabs(w.normal.z) > 0.6f || Dot(w.normal, dir) > -0.35f || (w.tags & ST_Wire)) { continue; }
		const Vec3 n = Norm(Flat(w.normal));
		const Vec3 stand(w.pos.x + n.x * kWallGap, w.pos.y + n.y * kWallGap, pos.z);
		Vec3 edge;
		if (!FindTop(stand, -n, 118.f, 258.f + extra * 0.5f, edge)) { continue; }
		const Vec3 hang(stand.x, stand.y, edge.z - kHang);
		if (!probe->Free(hang + Vec3(0.f, 0.f, 6.f), kRadius - 8.f, 170.f)) { continue; }
		pos = hang; vel = {}; wall = n; ledge = edge; yaw = DirYaw(-n);
		dashed = clouded = lifted = false; kicks = 0;
		Enter(Gait::Ledge);
		Emit(Step::Grab);
		return true;
	}
	// Thin edges such as awnings and eaves have no wall below them, so look for the top first.
	for (const float deep : {kRadius + 20.f, kRadius + 46.f + extra})
	{
		const Vec3 q = pos + dir * deep;
		const RayHit d = probe->Ray({q.x, q.y, pos.z + 252.f}, {q.x, q.y, pos.z + 124.f});
		if (!d.hit || d.normal.z < 0.62f || (d.tags & ST_Wire)) { continue; }
		const Vec3 a(pos.x, pos.y, d.pos.z - 5.f);
		const RayHit lip = probe->Ray(a, a + dir * (deep + 12.f));
		if (!lip.hit || std::fabs(lip.normal.z) > 0.6f || Dot(lip.normal, dir) > -0.35f) { continue; }
		const Vec3 n = Norm(Flat(lip.normal)), hang(lip.pos.x + n.x * kWallGap, lip.pos.y + n.y * kWallGap, d.pos.z - kHang);
		if (!probe->Free(hang + Vec3(0.f, 0.f, 6.f), kRadius - 8.f, 170.f)) { continue; }
		pos = hang; vel = {}; wall = n; ledge = {lip.pos.x, lip.pos.y, d.pos.z}; yaw = DirYaw(-n);
		dashed = clouded = lifted = false; kicks = 0;
		Enter(Gait::Ledge);
		Emit(Step::Grab);
		return true;
	}
	return false;
}

bool Stride::TryClimb(const Vec3& dir)
{
	if (noGrab > 0.f || grip <= 0.02f) { return false; }
	const Vec3 a = pos + Vec3(0.f, 0.f, 120.f);
	const RayHit w = probe->Ray(a, a + dir * (kRadius + 46.f));
	if (!w.hit || !(w.tags & ST_Rough) || (w.tags & (ST_NoClimb | ST_Wire)) || std::fabs(w.normal.z) > 0.55f || Dot(w.normal, dir) > -0.35f) { return false; }
	wall = Norm(Flat(w.normal));
	pos = {w.pos.x + wall.x * kWallGap, w.pos.y + wall.y * kWallGap, pos.z + (grounded ? 24.f : 0.f)};
	vel = {}; yaw = DirYaw(-wall); kicks = 0;
	Enter(Gait::Climb);
	Emit(Step::Grab, 1.f);
	return true;
}

bool Stride::TryWallRun(const StrideInput& in)
{
	if (!Has(Ability::Sidewinder) || !in.sprint || wallT <= 0.f || Len2D(vel) < 380.f || vel.z < -700.f || noGrab > 0.f) { return false; }
	const Vec3 dir = Norm(Flat(vel));
	for (const float s : {-1.f, 1.f})
	{
		const Vec3 side(-dir.y * s, dir.x * s, 0.f), a = pos + Vec3(0.f, 0.f, 90.f);
		const RayHit w = probe->Ray(a, a + Norm(side + dir * 0.35f) * (kRadius + 48.f));
		if (!w.hit || std::fabs(w.normal.z) > 0.4f || (w.tags & (ST_Wire | ST_Beam)) || Dot(w.normal, dir) < -0.75f) { continue; }
		const Vec3 n = Norm(Flat(w.normal));
		if (Dot(n, lastWall) > 0.9f && cornered) { continue; }
		wall = n;
		lastWall = n;
		Enter(Gait::WallRun, wallT);
		Emit(Step::WallRun, s);
		return true;
	}
	return false;
}

bool Stride::TryBar(const Vec3& dir)
{
	if (noGrab > 0.f) { return false; }
	for (int i = 0; i < 9; ++i)
	{
		// Bars are thin, so look down across the reach in front rather than straight at them.
		const Vec3 q = pos + dir * (20.f + 17.f * static_cast<float>(i));
		const RayHit h = probe->Ray({q.x, q.y, pos.z + 285.f}, {q.x, q.y, pos.z + 140.f});
		if (!h.hit || !(h.tags & ST_Beam)) { continue; }
		bar = h.pos;
		if (!Has(Ability::BeamSwing))
		{
			// Anyone can hang from a bar. Only the skill turns it into a swing.
			wall = -dir; ledge = bar; pos = {bar.x - dir.x * 12.f, bar.y - dir.y * 12.f, bar.z - kHang}; vel = {};
			Enter(Gait::Ledge);
			Emit(Step::Grab);
			return true;
		}
		wall = -dir;
		Warp(pos, 0.f, 0.62f, Gait::Swing);
		Emit(Step::Swing);
		return true;
	}
	return false;
}

bool Stride::TryHook(const StrideInput& in)
{
	if (!Has(Ability::SkyHook) || !in.hook) { return false; }
	const Vec3 look = Mat3::From({in.aimPitch, in.aimYaw, 0.f}).x, eye = pos + Vec3(0.f, 0.f, 150.f);
	float best = 0.80f;
	const Vec3* pick = nullptr;
	for (const Vec3& a : anchors)
	{
		const float d = Dist(a, eye);
		if (d > 2200.f || d < 200.f) { continue; }
		const float score = Dot(Norm(a - eye), look);
		if (score > best && !probe->Ray(eye, Mix(eye, a, 0.96f)).hit) { best = score; pick = &a; }
	}
	if (!pick) { return false; }
	to = *pick - Vec3(0.f, 0.f, 120.f);
	Enter(Gait::Hook, 1.4f);
	Emit(Step::Hook);
	return true;
}

void Stride::Land(const StrideInput& in)
{
	const float fall = std::max(-fallV, -vel.z); // the mover has usually stopped the body by now
	fallV = 0.f;
	const bool roll = rollT < 0.24f || (in.dropHeld && fall > 700.f);
	grounded = true;
	dashed = clouded = cornered = false;
	kicks = 0; wallT = Tune().wallRunSeconds; lastWall = {};
	braced = in.guardHeld && Has(Ability::Anchor);
	const float soft = 1480.f;       // about 6.6 m
	float hurt = fall > soft ? (fall - soft) * 0.062f : 0.f;
	if (roll)
	{
		hurt *= Has(Ability::SafeDescent) ? 0.25f : 0.6f;
		Emit(rollT < 0.11f ? Step::PerfectRoll : Step::Roll, fall);
	}
	hurt *= in.landScale;
	if (hurt > 1.f) { landDamage += hurt; }
	vel.z = 0.f;
	if (roll && fall > 420.f)
	{
		Enter(Gait::Roll, 0.46f / Mul(Stat::RollRecovery));
		if (Len2D(vel) < 520.f) { vel = YawDir(yaw) * 520.f; }
	}
	else
	{
		Emit(fall > 1100.f ? Step::HardLand : Step::Land, fall);
		Enter(Gait::Ground);
		if (fall > 1100.f) { vel *= 0.3f; sprintT = -0.28f; }
	}
}

void Stride::GroundTick(float dt, const StrideInput& in)
{
	const Tuning& T = Tune();
	const float wish = std::min(Len2D(in.move), 1.f) * in.control;
	const Vec3 dir = Norm(Flat(in.move), YawDir(yaw));
	const bool wire = (floorTags & ST_Wire) != 0, sure = Has(Ability::WireDance);
	const bool room = !crouched || probe->Free(pos + Vec3(0.f, 0.f, 6.f), kRadius - 6.f, 176.f);
	if (crouched && room && (in.stand || (in.sprint && wish > 0.4f))) { crouched = false; }
	float top = T.runSpeed * in.runScale, accel = 3600.f;
	sprintT = in.sprint && wish > 0.4f ? std::min(sprintT + dt, 1.f) : std::min(sprintT, 0.f) + (sprintT < 0.f ? dt : 0.f);
	const float speed = Len2D(vel);
	if (in.sprint && wish > 0.4f && sprintT >= 0.f && !crouched)
	{
		top = T.sprintSpeed * in.runScale;
		if (speed > T.runSpeed * 0.9f) { accel = T.sprintAccel * Mul(Stat::SprintAccel); }
	}
	if (sprintT < 0.f) { top *= 0.45f; }
	if (crouched) { top = std::min(top, 255.f * Mul(Stat::CrouchSpeed) * in.sneak); }
	// Water drags at her from the knee up.
	if (in.water > -1e8f) { top *= Lerp(1.f, in.wade, Smooth(35.f, 105.f, in.water - pos.z)); }
	if (wire && !sure) { top = std::min(top, 240.f); grip = std::max(0.f, grip - dt / (GripSeconds() * 0.8f * in.gripScale)); if (grip <= 0.f) { noGrab = 0.4f; pos += YawRight(yaw) * 30.f; grounded = false; Enter(Gait::Air); Emit(Step::Slip); return; } }
	else { grip = std::min(1.f, grip + dt / 2.2f); }

	if (gait == Gait::Slide || gait == Gait::Roll)
	{
		const bool slide = gait == Gait::Slide;
		height = slide ? 90.f : 110.f;
		vel = Flat(vel) * std::exp(-(slide ? 0.55f : 0.35f) * dt);
		vel += Flat(floorNormal) * (980.f * dt);
		if (wish > 0.1f) { const float s = Len2D(vel); vel = Norm(Mix(vel, dir * s, 1.f - std::exp(-3.f * dt))) * s; }
		const bool stuck = !probe->Free(pos + Vec3(0.f, 0.f, 6.f), kRadius - 6.f, 176.f);
		if (t >= hold && !stuck)
		{
			height = 180.f;
			if (slide && Has(Ability::LowProfile) && wish > 0.1f) { vel = Norm(vel) * std::max(Len2D(vel), T.sprintSpeed); }
			Enter(Gait::Ground);
		}
		else if (stuck && Len2D(vel) < 300.f) { vel = Norm(vel, YawDir(yaw)) * 300.f; }
	}
	else
	{
		height = crouched ? 120.f : 180.f;
		// Speed above the target bleeds off slowly, so slides and drops keep their momentum.
		if (speed > top && wish > 0.1f) { const float s = std::max(top, speed - 700.f * dt); vel = Norm(Mix(Norm(Flat(vel)), dir, 1.f - std::exp(-9.f * dt))) * s; }
		else
		{
			const Vec3 want = dir * (top * wish), d = want - Flat(vel);
			const float l = Len(d), cap = (wish > 0.05f ? accel : 4600.f) * dt;
			vel = Flat(vel) + (l > cap ? d * (cap / l) : d);
		}
		if (Len2D(vel) > 40.f && in.control > 0.5f) { yaw += Wrap180(DirYaw(vel) - yaw) * (1.f - std::exp(-14.f * dt)); }
	}

	const Vec3 ahead = wish > 0.2f ? dir : Norm(Flat(vel), YawDir(yaw));
	if (in.canTraverse && gait != Gait::Roll)
	{
		if ((in.sprint || in.jump) && wish > 0.2f && gait == Gait::Ground && TryVault(in, ahead)) { return; }
		if (in.drop && gait == Gait::Ground && Len2D(vel) > 430.f)
		{
			Enter(Gait::Slide, T.slideTime * (Has(Ability::LowProfile) ? 1.25f : 1.f));
			vel = Norm(vel) * std::max(Len2D(vel), T.slideSpeed);
			height = 90.f;
			Emit(Step::Slide);
			return;
		}
		if (in.drop && gait == Gait::Ground && (!crouched || room)) { crouched = !crouched; }
	}
	const bool wantsJump = jumpT < T.jumpBuffer && in.control > 0.4f && in.canTraverse;
	if (wantsJump && room && (gait != Gait::Slide || probe->Free(pos + Vec3(0.f, 0.f, 6.f), kRadius - 6.f, 176.f)))
	{
		jumpT = 9.f;
		// Space against a wall climbs. Space in the open jumps.
		if (wish > 0.2f && (TryLedge(ahead, 0.f) || TryClimb(ahead))) { grounded = false; height = 180.f; return; }
		vel.z = T.jumpSpeed;
		grounded = false; height = 180.f; offT = 9.f;
		Enter(Gait::Air);
		Emit(Step::Jump);
	}
}

void Stride::AirTick(float dt, const StrideInput& in)
{
	const Tuning& T = Tune();
	const float wish = std::min(Len2D(in.move), 1.f) * in.control;
	const Vec3 dir = Norm(Flat(in.move), YawDir(yaw));
	height = 180.f;
	// Steer without adding speed beyond a run, so momentum survives a leap.
	const float cap = std::max(Len2D(vel), T.runSpeed * wish);
	Vec3 f = Flat(vel) + dir * (wish * 1500.f * dt);
	if (Len2D(f) > cap) { f = Norm(f) * cap; }
	const float rise = vel.z > 0.f && !in.jumpHeld ? 1.45f : 1.f;
	vel = {f.x + in.wind.x * dt, f.y + in.wind.y * dt, std::max(vel.z - T.gravity * rise * dt, -3200.f)};
	if (Len2D(vel) > 200.f && in.control > 0.5f) { yaw += Wrap180(DirYaw(vel) - yaw) * (1.f - std::exp(-7.f * dt)); }
	// Wedged between steep faces: let a jump work, so nobody is ever stuck.
	stall = Dist(pos, lastAir) < 60.f * dt ? stall + dt : 0.f;
	lastAir = pos;
	if (stall > 0.35f) { offT = 0.f; vel.z = std::max(vel.z, -60.f); }
	if (!in.canTraverse) { return; }

	if (jumpT < T.jumpBuffer && offT < T.edgeGrace && vel.z <= 40.f)
	{
		jumpT = 9.f; offT = 9.f; vel.z = T.jumpSpeed;
		Emit(Step::Jump, 1.f);
		return;
	}
	const Vec3 ahead = wish > 0.2f ? dir : Norm(Flat(vel), YawDir(yaw));
	if (TryHook(in)) { return; }
	if (in.dash && !dashed && Has(Ability::ThreadStep))
	{
		dashed = true;
		vel = (wish > 0.2f ? dir : YawDir(yaw)) * T.airDashSpeed;
		yaw = DirYaw(vel);
		Enter(Gait::Dash, T.airDashTime);
		Emit(Step::Dash);
		return;
	}
	if ((wish > 0.2f || in.jumpHeld) && vel.z < 420.f)
	{
		if (TryBar(ahead)) { return; }
		if (TryLedge(ahead, in.jumpHeld ? 16.f : 0.f)) { return; }
	}
	if (jumpT < T.jumpBuffer)
	{
		const Vec3 a = pos + Vec3(0.f, 0.f, 90.f);
		for (const Vec3& d : {ahead, YawRight(DirYaw(ahead)), -YawRight(DirYaw(ahead)), -ahead})
		{
			const RayHit w = probe->Ray(a, a + d * (kRadius + 44.f));
			if (!w.hit || std::fabs(w.normal.z) > 0.5f || (w.tags & (ST_Wire | ST_Beam))) { continue; }
			const Vec3 n = Norm(Flat(w.normal));
			// The same wall can be kicked once. Two facing walls can be climbed by kicking between them.
			if (Dot(n, lastWall) > 0.8f && kicks > 0) { if (wish > 0.2f && TryClimb(d)) { jumpT = 9.f; return; } continue; }
			jumpT = 9.f; ++kicks; lastWall = n;
			vel = n * 520.f + Flat(vel - n * std::min(0.f, Dot(vel, n))) * 0.55f + Vec3(0.f, 0.f, 620.f);
			vel += n * std::max(0.f, -Dot(Flat(vel), n));
			noGrab = 0.12f; wall = n; yaw = DirYaw(vel);
			Emit(Step::WallKick);
			return;
		}
	}
	if (in.jumpHeld && wish > 0.2f && t > 0.12f && vel.z < 160.f && !in.sprint && TryClimb(ahead)) { return; }
	(void)TryWallRun(in);
}

void Stride::WallRunTick(float dt, const StrideInput& in)
{
	const Tuning& T = Tune();
	Vec3 along = Flat(vel) - wall * Dot(vel, wall);
	along = Norm(along, YawDir(yaw));
	const Vec3 a = pos + Vec3(0.f, 0.f, 90.f);
	const RayHit w = probe->Ray(a, a - wall * (kRadius + 70.f));
	wallT -= dt;
	if (!w.hit)
	{
		// Corner Turn: wrap around one outside corner.
		if (Has(Ability::CornerTurn) && !cornered)
		{
			const Vec3 b = a + along * 60.f - wall * (kRadius + 60.f);
			const RayHit c = probe->Ray(b, b - along * 130.f);
			if (c.hit && std::fabs(c.normal.z) < 0.4f)
			{
				cornered = true;
				const Vec3 old = wall;
				wall = Norm(Flat(c.normal));
				lastWall = wall;
				pos = {c.pos.x + wall.x * (kWallGap + 4.f), c.pos.y + wall.y * (kWallGap + 4.f), pos.z};
				vel = Norm(-old - wall * Dot(-old, wall)) * T.wallRunSpeed + Vec3(0.f, 0.f, 60.f);
				yaw = DirYaw(vel);
				return;
			}
		}
		Enter(Gait::Air);
		return;
	}
	wall = Norm(Flat(w.normal));
	const float k = t / std::max(hold, 0.01f);
	vel = along * T.wallRunSpeed + Vec3(0.f, 0.f, Lerp(150.f, -210.f, k));
	vel += wall * ((kWallGap + 2.f - w.dist) * 8.f);
	yaw = DirYaw(along);
	if (jumpT < T.jumpBuffer)
	{
		jumpT = 9.f;
		vel = along * 700.f + wall * 480.f + Vec3(0.f, 0.f, 610.f);
		noGrab = 0.15f;
		Enter(Gait::Air);
		Emit(Step::WallKick);
	}
	else if (!in.sprint || t >= hold || wallT <= 0.f || probe->Ray(a, a + along * 70.f).hit)
	{
		noGrab = 0.05f;
		Enter(Gait::Air);
		(void)TryLedge(along, 20.f);
	}
}

/** Leaves a wall over its top edge. */
bool Stride::TopOut(float up, float along)
{
	Vec3 edge;
	if (!FindTop(pos + Vec3(wall.y, -wall.x, 0.f) * along, -wall, 96.f, 236.f + up, edge)) { return false; }
	const Vec3 stand = Vec3(edge.x, edge.y, edge.z) - wall * 12.f;
	if (!probe->Free(stand + Vec3(0.f, 0.f, 10.f), kRadius - 8.f, 150.f)) { return false; }
	vel = {};
	Warp({stand.x, stand.y, stand.z + 4.f}, 0.f, Clamp((stand.z - pos.z) / 420.f, 0.30f, 0.55f), Gait::Mantle);
	Emit(Step::PullUp);
	return true;
}

/** Deals with anything that juts out above: hangs from a narrow course, or swings out and over a wide eave. */
bool Stride::Eave()
{
	const Vec3 head = pos + Vec3(0.f, 0.f, 150.f), tight = head - wall * 26.f;
	RayHit roof = probe->Ray(tight, tight + Vec3(0.f, 0.f, 108.f));
	if (!roof.hit || roof.normal.z > -0.25f) { roof = probe->Ray(head, head + Vec3(0.f, 0.f, 150.f)); }
	if (!roof.hit || roof.normal.z > -0.25f) { return false; }
	for (float d = 0.f; d <= 330.f; d += 10.f)
	{
		const Vec3 q = pos + wall * d, inner = q - wall * (kRadius + 4.f);
		if (probe->Ray(inner + Vec3(0.f, 0.f, 20.f), {inner.x, inner.y, roof.pos.z + 220.f}).hit) { continue; }
		const Vec3 in = inner - wall * 16.f;
		const RayHit top = probe->Ray({in.x, in.y, roof.pos.z + 220.f}, {in.x, in.y, roof.pos.z - 200.f});
		if (!top.hit || top.normal.z < 0.6f) { return false; }
		const Vec3 stand = in - wall * 40.f;
		const float z = probe->Ground({stand.x, stand.y, top.pos.z + 160.f}, 320.f);
		if (z > top.pos.z - 60.f && probe->Free({stand.x, stand.y, z + 14.f}, kRadius - 8.f, 150.f))
		{
			if (grip < 0.10f) { return false; }
			grip -= 0.08f;
			ledge = top.pos;
			Warp({stand.x, stand.y, z + 4.f}, 30.f, 0.80f, Gait::Mantle);
			bar = q;                   // passes outside the edge on the way
			Emit(Step::PullUp, 1.f);
			return true;
		}
		if (top.pos.z - pos.z > 268.f) { return false; }
		const Vec3 a(q.x, q.y, top.pos.z - 6.f);
		const RayHit lip = probe->Ray(a, a - wall * 90.f);
		if (!lip.hit) { return false; }
		const Vec3 hang(lip.pos.x + wall.x * kWallGap, lip.pos.y + wall.y * kWallGap, top.pos.z - kHang);
		if (!probe->Free(hang + Vec3(0.f, 0.f, 6.f), kRadius - 8.f, 160.f)) { return false; }
		ledge = {lip.pos.x, lip.pos.y, top.pos.z};
		Warp(hang, 0.f, 0.24f, Gait::Mantle);
		ends = Ends::Ledge;
		Emit(Step::Grab);
		return true;
	}
	return false;
}

void Stride::ClimbTick(float dt, const StrideInput& in)
{
	const Tuning& T = Tune();
	const Vec3 right(wall.y, -wall.x, 0.f);          // to Ren's right while facing the wall
	const float side = Dot(in.move, right), up = Dot(in.move, -wall);
	const bool moving = Len2D(in.move) > 0.2f;
	grip = std::max(0.f, grip - dt / (GripSeconds() * in.gripScale) * (moving ? 1.f : 0.45f));
	if (grip < 0.2f && std::fmod(t, 0.6f) < dt) { Emit(Step::GripLow, grip); }
	yaw = DirYaw(-wall);
	vel = {};
	hasHold = false;

	if (grip <= 0.f) { Emit(Step::Slip); noGrab = 0.6f; vel = wall * 120.f; Enter(Gait::Air); return; }
	if (in.drop) { Emit(Step::Drop); noGrab = 0.35f; vel = wall * 60.f; Enter(Gait::Air); return; }
	if (jumpT < T.jumpBuffer)
	{
		jumpT = 9.f;
		if (up < -0.3f || !moving)
		{
			const bool reachOut = Has(Ability::Backdraft);
			vel = wall * (reachOut ? 900.f : 520.f) + Vec3(0.f, 0.f, reachOut ? 600.f : 520.f);
			yaw = DirYaw(wall); noGrab = 0.18f; lastWall = wall; ++kicks;
			Enter(Gait::Air);
			Emit(Step::WallKick, 1.f);
			return;
		}
		// A lunge up the wall costs grip but gains height.
		grip = std::max(0.f, grip - 0.06f);
		const Vec3 go = Vec3(0.f, 0.f, 70.f) * std::max(up, 0.2f) + right * (side * 60.f);
		if (!probe->Ray(pos + Vec3(0.f, 0.f, 150.f), pos + go + Vec3(0.f, 0.f, 170.f)).hit) { vel = go * (1.f / std::max(dt, 0.004f)) * 0.5f; }
	}
	if (up > 0.2f && (TopOut(0.f) || Eave())) { return; }
	if (up < -0.2f && probe->Ground(pos + Vec3(0.f, 0.f, 20.f), 46.f) > -1e8f) { grounded = true; Enter(Gait::Ground); return; }

	const Vec3 chest = pos + Vec3(0.f, 0.f, 100.f);
	Vec3 want = Vec3(0.f, 0.f, up * T.climbSpeed) + right * (side * T.climbSpeed * 0.85f);
	if (std::fabs(side) > 0.2f)
	{
		const Vec3 s = right * (side > 0.f ? 1.f : -1.f);
		const RayHit in1 = probe->Ray(chest, chest + s * (kRadius + 22.f));
		if (in1.hit && std::fabs(in1.normal.z) < 0.5f && (in1.tags & ST_Rough))
		{
			// Inside corner: turn onto the next face.
			wall = Norm(Flat(in1.normal));
			pos = {in1.pos.x + wall.x * kWallGap, in1.pos.y + wall.y * kWallGap, pos.z};
			return;
		}
		const Vec3 next = chest + s * 34.f;
		if (!probe->Ray(next, next - wall * (kRadius + 50.f)).hit)
		{
			// Outside corner: wrap around it if the next face is climbable.
			const Vec3 b = chest + s * 60.f - wall * (kWallGap + 40.f);
			const RayHit c = probe->Ray(b, b - s * 140.f);
			if (c.hit && std::fabs(c.normal.z) < 0.5f && (c.tags & ST_Rough))
			{
				const Vec3 n = Norm(Flat(c.normal)), q(c.pos.x + n.x * kWallGap, c.pos.y + n.y * kWallGap, pos.z);
				if (probe->Free(q, kRadius - 10.f, 170.f)) { wall = n; pos = q; return; }
			}
			want -= s * Dot(want, s);
		}
	}
	const RayHit w = probe->Ray(chest, chest - wall * (kRadius + 60.f));
	if (!w.hit || (w.tags & ST_NoClimb))
	{
		const RayHit foot = probe->Ray(pos + Vec3(0.f, 0.f, 30.f), pos + Vec3(0.f, 0.f, 30.f) - wall * (kRadius + 60.f));
		if (!foot.hit) { if (!TryLedge(-wall, 20.f)) { Enter(Gait::Air); } return; }
		if (up > 0.f && !TopOut(40.f)) { want.z = 0.f; }
	}
	else
	{
		wall = Norm(Mix(wall, Norm(Flat(w.normal)), 0.5f));
		want += wall * ((kWallGap - w.dist) * 10.f);
	}
	if (up > 0.f && probe->Ray(chest, chest + Vec3(0.f, 0.f, 96.f)).hit) { want.z = std::min(want.z, 0.f); }
	vel += want;
	// The next handhold, for the camera and the hands.
	const Vec3 look = pos + Vec3(0.f, 0.f, 205.f + 60.f * std::max(0.f, up)) + right * (side * 60.f);
	const RayHit h = probe->Ray(look, look - wall * 110.f);
	hasHold = h.hit;
	ledge = h.hit ? h.pos : pos + Vec3(0.f, 0.f, 200.f);
}

void Stride::LedgeTick(float dt, const StrideInput& in)
{
	const Tuning& T = Tune();
	const Vec3 right(wall.y, -wall.x, 0.f);
	const float side = Dot(in.move, right), up = Dot(in.move, -wall);
	grip = std::min(1.f, grip + dt / 5.f);           // ledges are a safe rest
	yaw = DirYaw(-wall);
	vel = {};
	hasHold = true;
	if (t < 0.10f) { return; }
	if (in.drop) { Emit(Step::Drop); noGrab = 0.35f; vel = wall * 40.f; Enter(Gait::Air); return; }
	if (jumpT < T.jumpBuffer)
	{
		jumpT = 9.f;
		if (up < -0.3f)
		{
			vel = wall * (Has(Ability::Backdraft) ? 900.f : 560.f) + Vec3(0.f, 0.f, 600.f);
			yaw = DirYaw(wall); noGrab = 0.18f;
			Enter(Gait::Air);
			Emit(Step::WallKick, 1.f);
			return;
		}
		if (TopOut(40.f)) { return; }
		if (TryClimb(-wall)) { return; }
	}
	if (up > 0.6f && t > 0.22f)
	{
		if (TopOut(40.f)) { return; }
		// A bollard or a post stands right above his hands: up beside it.
		for (const float along : {35.f, -35.f, 65.f, -65.f}) { if (TopOut(0.f, along)) { return; } }
		// Too shallow to stand on: put a foot on it and carry on up the face above.
		const Vec3 above(pos.x, pos.y, ledge.z + 90.f);
		const RayHit w = probe->Ray(above, above - wall * (kRadius + 110.f));
		if (w.hit && (w.tags & ST_Rough) && !(w.tags & ST_NoClimb) && std::fabs(w.normal.z) < 0.55f)
		{
			const Vec3 n = Norm(Flat(w.normal)), q(w.pos.x + n.x * kWallGap, w.pos.y + n.y * kWallGap, ledge.z + 5.f);
			if (probe->Free(q + Vec3(0.f, 0.f, 8.f), kRadius - 10.f, 150.f)) { Warp(q, 0.f, 0.42f, Gait::Mantle); ends = Ends::Climb; return; }
		}
		if (Eave()) { return; }
	}
	if (std::fabs(side) > 0.3f)
	{
		const Vec3 s = right * (side > 0.f ? 1.f : -1.f);
		Vec3 edge;
		const Vec3 q = pos + s * 30.f;
		if (FindTop(q, -wall, 150.f, 236.f, edge) && !probe->Ray(pos + Vec3(0.f, 0.f, 100.f), q + s * kRadius + Vec3(0.f, 0.f, 100.f)).hit)
		{
			vel = s * T.shimmySpeed + Vec3(0.f, 0.f, (edge.z - kHang - pos.z) * 6.f);
			ledge = edge;
		}
		else
		{
			// Shimmy around an outside corner.
			const Vec3 b = pos + Vec3(0.f, 0.f, 168.f) + s * 62.f - wall * (kWallGap + 40.f);
			const RayHit c = probe->Ray(b, b - s * 150.f);
			if (c.hit && std::fabs(c.normal.z) < 0.5f)
			{
				const Vec3 n = Norm(Flat(c.normal)), r(c.pos.x + n.x * kWallGap, c.pos.y + n.y * kWallGap, pos.z);
				if (FindTop(r, -n, 150.f, 236.f, edge) && probe->Free(r + Vec3(0.f, 0.f, 6.f), kRadius - 10.f, 165.f)) { wall = n; pos = {r.x, r.y, edge.z - kHang}; ledge = edge; }
			}
		}
	}
}

void Stride::Script(float dt, const StrideInput& in)
{
	const float k = Clamp01(t / std::max(hold, 0.01f));
	const Vec3 before = pos;
	if (gait == Gait::Swing)
	{
		// Half a pendulum under the bar.
		const Vec3 dir = -wall;
		const float a = Lerp(-62.f, 68.f, Smooth(0.f, 1.f, k)) * kDeg;
		const Vec3 at = bar + dir * (std::sin(a) * 165.f) - Vec3(0.f, 0.f, std::cos(a) * 165.f + 40.f);
		pos = Mix(from, at, Smooth(0.f, 0.22f, k));
		yaw = DirYaw(dir);
		vel = (pos - before) * (1.f / std::max(dt, 0.001f));
		if (k >= 1.f || (k > 0.55f && jumpT < Tune().jumpBuffer))
		{
			const bool jump = jumpT < Tune().jumpBuffer;
			jumpT = 9.f; noGrab = 0.3f;
			vel = dir * (jump ? 1020.f : 760.f) + Vec3(0.f, 0.f, jump ? 720.f : 380.f);
			Enter(Gait::Air);
			Emit(Step::Jump);
		}
		return;
	}
	if (gait == Gait::Vault)
	{
		Vec3 p = Mix(from, to, k);
		p.z = Lerp(from.z, to.z, Smooth(0.35f, 1.f, k)) + arcH * std::sin(kPi * k);
		if (to.z > from.z + 30.f) { p.z = Lerp(from.z, to.z, Smooth(0.f, 0.7f, k)) + arcH * std::sin(kPi * k); }
		pos = p;
		if (in.jump) { springy = true; }
		if (k >= 1.f)
		{
			pos = to;
			const Vec3 dir = Norm(Flat(to - from), YawDir(yaw));
			vel = dir * std::max(exitSpeed, 520.f);
			yaw = DirYaw(dir);
			if (springy && (Has(Ability::SpringHeel) || jumpT < Tune().jumpBuffer))
			{
				vel.z = Has(Ability::SpringHeel) ? 940.f : Tune().jumpSpeed;
				grounded = false; jumpT = 9.f;
				Enter(Gait::Air);
				Emit(Step::Jump);
			}
			else { grounded = true; Enter(Gait::Ground); }
			springy = false;
		}
		return;
	}
	// Mantle: up first, then in. Eaves pass outside the edge.
	if (Dist(from, to) > 1.f && arcH > 20.f)
	{
		const Vec3 mid(bar.x, bar.y, to.z - 60.f);
		pos = k < 0.55f ? Mix(from, mid, Smooth(0.f, 0.55f, k)) : Mix(mid, to, Smooth(0.55f, 1.f, k)) + Vec3(0.f, 0.f, 40.f * std::sin(kPi * (k - 0.55f) / 0.45f));
	}
	else { pos = {Lerp(from.x, to.x, Smooth(0.45f, 1.f, k)), Lerp(from.y, to.y, Smooth(0.45f, 1.f, k)), Lerp(from.z, to.z, Smooth(0.f, 0.62f, k)) + 5.f * std::sin(kPi * k)}; }
	yaw = DirYaw(-wall);
	vel = {};
	if (k >= 1.f)
	{
		pos = to;
		if (ends != Ends::Ground) { Enter(ends == Ends::Climb ? Gait::Climb : Gait::Ledge); return; }
		grounded = true;
		vel = -wall * (Len2D(in.move) > 0.2f ? 380.f : 60.f);
		dashed = clouded = cornered = false;
		kicks = 0; wallT = Tune().wallRunSeconds;
		Enter(Gait::Ground);
	}
}

bool Stride::Lift(float speed)
{
	if (gait != Gait::Air || lifted) { return false; }
	lifted = true;
	vel.z = std::max(vel.z, 0.f) * 0.3f + speed;
	offT = 9.f;
	Emit(Step::Cloud);
	return true;
}

void Stride::Saddle(const Vec3& at, float facing, float canter, float gallop, float turn, float jump, const Vec3& speed, Mount who)
{
	pos = at; yaw = facing; height = 230.f;
	rideCanter = canter; rideGallop = gallop; rideTurn = turn; rideJump = jump;
	pace = std::max(0.f, Dot(Flat(speed), YawDir(facing))); vel = YawDir(yaw) * pace;
	turnRate = hopDir = sideT = airT = rideFall = beat = 0.f;
	reins = Reins(); back = who;
	jumpT = rollT = 9.f; dashed = clouded = cornered = false; kicks = 0; grip = 1.f; hasHold = false; firmKnown = false;
	grounded = true;
	Enter(Gait::Ride);
	Emit(Step::Mount);
}
void Stride::Unsaddle(const Vec3& at, float facing, const Vec3& speed)
{
	pos = at; yaw = facing; height = 180.f; vel = speed; pace = turnRate = 0.f; braking = false;
	jumpT = rollT = 9.f;
	if (gait != Gait::Ride) { return; }
	if (grounded && Len2D(speed) > 380.f) { Enter(Gait::Roll, 0.5f); }
	else { Enter(grounded ? Gait::Ground : Gait::Air); }
	Emit(Step::Dismount);
}

/** Heavy, quick and steady: speed builds, turns widen with it, and walls stop the nose before the body. */
/** Which way round something in the path, as an angle off `heading`. Zero when the way is clear or shut altogether. */
float Stride::Veer(float heading, float reach) const
{
	const auto Open = [&](float a) { return Way(a, reach); };
	if (Open(heading)) { return 0.f; }
	const float first = veer != 0.f ? (veer > 0.f ? 1.f : -1.f) : (turnRate < 0.f ? -1.f : 1.f);
	for (const float a : {16.f, 30.f, 46.f, 64.f}) { for (const float s : {first, -first}) { if (Open(heading + a * s)) { return a * s; } } }
	return 0.f;
}

/** Looks for a narrow way `far` ahead along `dir`. True when there is one, with how far its middle lies to the right. */
bool Stride::Trail(const Vec3& dir, float far, float& off) const
{
	const Vec3 r = YawRight(DirYaw(dir)), c = pos + dir * far;
	const float up = 230.f + far * 0.15f, down = (grounded ? 120.f : 520.f) + far * 0.2f, step = 34.f + far * 0.02f;
	const auto On = [&](float o) { const RayHit h = probe->Ray(c + r * o + Vec3(0.f, 0.f, up), c + r * o - Vec3(0.f, 0.f, down)); return h.hit && (h.tags & ST_Trail) != 0u; };
	float lo = 1e9f, hi = -1e9f;
	for (int i = -6; i <= 6; ++i) { const float o = step * static_cast<float>(i); if (On(o)) { lo = std::min(lo, o); hi = std::max(hi, o); } }
	if (lo > hi) { return false; }
	// Both edges to a hand's breadth, or the middle would jump about from look to look.
	for (float s = step * 0.5f; s > 6.f; s *= 0.5f) { lo += On(lo - s) ? -s : 0.f; hi += On(hi + s) ? s : 0.f; }
	off = (lo + hi) * 0.5f;
	return true;
}
/** Sure feet: finds the line of a narrow way under or ahead of the animal, on the ground and in the middle of a leap. */
void Stride::FindTrail(float dt, const Vec3& move, bool on)
{
	trailT = std::max(0.f, trailT - dt);
	if ((trailLook -= dt) > 0.f) { return; }
	trailLook = 0.07f;
	const Vec3 dir = on && trailT > 0.f ? trailDir : on ? YawDir(yaw) : move;
	Vec3 p[2];
	int n = 0;
	for (const float far : {20.f, 420.f, 860.f, 1400.f})
	{
		if (n == 2 || (n == 0 && far < 100.f && !on)) { continue; }
		float mid = 0.f;
		if (Trail(dir, far, mid)) { p[n++] = pos + dir * far + YawRight(DirYaw(dir)) * mid; }
	}
	if (n < 2) { return; }
	const Vec3 line = Norm(Flat(p[1] - p[0]));
	if (Dot(line, dir) < 0.85f) { return; }
	trailAt = p[0]; trailDir = line; trailT = 0.4f;
}

void Stride::RideTick(float dt, const StrideInput& in)
{
	const Tuning& T = Tune();
	height = reins.low ? 178.f : 230.f;
	const float push = std::min(Len2D(in.move), 1.f);
	sideT = std::max(0.f, sideT - dt);
	if (!grounded)
	{
		airT += dt;
		rideFall = std::min(rideFall, vel.z);
		vel.z = std::max(vel.z - T.gravity * dt, -2600.f);
		if (push > 0.1f) { turnRate = Damp(turnRate, Clamp(Wrap180(DirYaw(in.move) - yaw) * 1.4f, -45.f, 45.f), 5.f, dt); yaw = Wrap180(yaw + turnRate * dt); }
		Vec3 flat = YawDir(yaw) * pace;
		if (!(in.shy & ST_Trail) && push > 0.1f)
		{
			// Over a narrow way the leap is bent to come down on it.
			FindTrail(dt, Norm(Flat(vel), YawDir(yaw)), true);
			if (trailT > 0.f && Dot(trailDir, Norm(Flat(in.move))) > 0.8f)
			{
				const Vec3 side = YawRight(DirYaw(trailDir));
				const float want0 = Clamp(Dot(trailAt - pos, side) * 3.2f, -300.f, 300.f), have = Dot(vel, side);
				vel += side * (Damp(have, want0, 7.f, dt) - have);
				yaw = Wrap180(yaw + Clamp(Wrap180(DirYaw(trailDir) - yaw), -50.f * dt, 50.f * dt));
				flat = trailDir * pace + side * Dot(vel, side);
			}
		}
		vel.x = Damp(vel.x, flat.x, 2.f, dt); vel.y = Damp(vel.y, flat.y, 2.f, dt);
		return;
	}
	if (airT > 0.12f)
	{
		// Four legs land softer than two.
		const float fall = -rideFall;
		Emit(fall > 1500.f ? Step::HardLand : Step::Land, fall);
		if (fall > 1750.f) { landDamage = (fall - 1750.f) * 0.05f; }
		if (fall <= 1500.f && airT > 0.3f) { reins.clean = 0.6f; reins.spill = pace; }
		pace *= fall > 1500.f ? 0.45f : 0.9f;
		beat = HorseRig::Lead(pace, back);
	}
	airT = rideFall = 0.f;

	braking = in.dropHeld;
	const float wade = in.water - pos.z, deep = in.water > -1e8f ? Smooth(in.ford - 50.f, in.ford, wade) : 0.f;
	const float climb = -Dot(Flat(floorNormal), YawDir(yaw)) / std::max(floorNormal.z, 0.3f);
	float want = braking ? 0.f : (in.sprint && !in.spent ? rideGallop * (reins.spur > 0.f ? 1.25f : 1.f) : rideCanter) * (push < 0.1f ? 0.f : push) * in.going * (1.f - in.steep * Smooth(0.36f, 1.f, climb));
	want = std::min(want, Lerp(1e5f, 480.f, deep));
	want = std::min({want, in.crowd, reins.cap});
	const float swift = Smooth(200.f, 1900.f, pace);
	if (push > 0.1f)
	{
		// She has eyes of her own: a post or a parked cart is passed, not struck. A wall across the way still stops her.
		if ((veerT -= dt) <= 0.f) { veerT = 0.08f; veer = pace > 120.f || std::fabs(Wrap180(DirYaw(in.move) - yaw)) < 30.f ? Veer(DirYaw(in.move), Clamp(pace * 0.48f, 300.f, 860.f)) : 0.f; }
		// Sure feet keep to the middle of a narrow way by themselves. Ren only says whether to go on.
		float steer = DirYaw(in.move) + veer;
		if (!(in.shy & ST_Trail))
		{
			const bool on = (floorTags & ST_Trail) != 0u;
			if (on || pace > 420.f) { FindTrail(dt, Norm(Flat(in.move)), on); }
			if (trailT > 0.f && std::fabs(Wrap180(DirYaw(trailDir) - DirYaw(in.move))) < (on ? 60.f : 34.f))
			{
				// Aim at a point on its middle, further ahead the faster it goes.
				const Vec3 aim = trailAt + trailDir * (Dot(Flat(pos - trailAt), trailDir) + 190.f + pace * 0.42f) - pos;
				if (on || std::fabs(Wrap180(DirYaw(aim) - DirYaw(in.move))) < 26.f) { steer = DirYaw(aim); veer = 0.f; }
			}
		}
		const float off = Wrap180(steer - yaw), most = Lerp(215.f, 88.f, swift) * rideTurn * reins.nimble;
		turnRate = Damp(turnRate, Clamp(off * 3.4f * reins.nimble, -most, most), 9.f * reins.nimble, dt);
		want *= Lerp(1.f, 0.30f, Smooth(45.f, 140.f, std::fabs(off)));
		if (pace < 90.f && std::fabs(off) > 80.f) { want = 0.f; }
		want = std::max(want, reins.least);
	}
	else { turnRate = Damp(turnRate, 0.f, 9.f, dt); veer = 0.f; }
	yaw = Wrap180(yaw + turnRate * dt);

	const float rate = reins.rate > 0.f ? reins.rate : braking ? 2600.f : want < pace ? (push < 0.1f ? 760.f : 1100.f) : Lerp(900.f, 560.f, swift) * Mul(Stat::MountAccel);
	pace = Approach(pace, want, rate * dt);
	const Vec3 ahead = YawDir(yaw);
	// The nose is well in front of the capsule.
	const Vec3 breast = pos + Vec3(0.f, 0.f, 105.f);
	const float feel = 118.f + pace * 0.10f;
	const RayHit nose = probe->Ray(breast, breast + ahead * feel);
	if (nose.hit && std::fabs(nose.normal.z) < 0.6f)
	{
		const float room = std::max(nose.dist - 112.f, 0.f), into = std::max(0.f, -Dot(ahead, Norm(Flat(nose.normal))));
		pace = std::min(pace, Lerp(1e5f, room * 9.f, Smooth(0.15f, 0.5f, into)));
	}
	// Ground it will not trust, seen in good time to stop short of it.
	balkT = std::max(0.f, balkT - dt);
	bool refuse = false;
	if (in.shy != 0u && (floorTags & in.shy))
	{
		// A leap has carried it there. It may walk back or down, never up or on, unless firm ground is a few steps away.
		refuse = climb > 0.10f || (firmKnown && climb > -0.05f && Dot(ahead, Norm(Flat(firm - pos), ahead)) < 0.2f);
		for (float s = 130.f; refuse && s < 320.f; s += 60.f)
		{
			const Vec3 q = pos + ahead * s;
			const RayHit f = probe->Ray(q + Vec3(0.f, 0.f, 120.f + s * 0.5f), q - Vec3(0.f, 0.f, 120.f));
			if (f.hit && !(f.tags & in.shy) && f.normal.z > 0.8f) { refuse = false; }
		}
		if (refuse) { pace = 0.f; if (push > 0.1f && balkT <= 0.f) { balkT = 4.f; Emit(Step::Balk, static_cast<float>(floorTags & in.shy)); } }
	}
	else if (in.shy != 0u)
	{
		firm = pos; firmKnown = true;
		const float far = 190.f + pace * pace / 5200.f;
		for (float s = 130.f; s <= far; s += 60.f)
		{
			const Vec3 q = pos + ahead * s;
			const RayHit f = probe->Ray(q + Vec3(0.f, 0.f, 120.f + s * 0.5f), q - Vec3(0.f, 0.f, 160.f + s * 0.4f));
			if (!f.hit || !(f.tags & in.shy)) { continue; }
			pace = std::min(pace, std::sqrt(2.f * 2400.f * std::max(s - 135.f, 0.f)));
			if (pace < 60.f && push > 0.1f && balkT <= 0.f) { balkT = 4.f; Emit(Step::Balk, static_cast<float>(f.tags & in.shy)); }
			break;
		}
	}
	if (in.dash && sideT <= 0.f && pace > 140.f)
	{
		const Vec3 r = YawRight(yaw);
		float way = push > 0.1f ? Dot(in.move, r) : 0.f;
		if (std::fabs(way) < 0.15f) { way = turnRate; }
		const float s = way < 0.f ? -1.f : 1.f;
		for (const float k : {s, -s})
		{
			const Vec3 q = pos + r * (k * 170.f) + ahead * (pace * 0.15f);
			const float g = probe->Ground(q + Vec3(0.f, 0.f, 90.f), 260.f);
			if (std::fabs(g - pos.z) < 70.f && probe->Free({q.x, q.y, std::max(g, pos.z) + 40.f}, 52.f, 150.f)) { hopDir = k; sideT = 0.36f; Emit(Step::Slide); break; }
		}
	}
	const float side = sideT > 0.f ? hopDir * 700.f * Smooth(0.f, 0.16f, sideT) : 0.f;
	vel = ahead * pace + YawRight(yaw) * side;
	Hoofbeat(dt, side);
	if (jumpT < T.jumpBuffer && !braking && !refuse && deep < 0.8f)
	{
		jumpT = 9.f;
		vel.z = rideJump;
		grounded = false; airT = 0.001f;
		Emit(Step::Jump);
	}
	grip = std::min(1.f, grip + dt / 3.f);
}

void Stride::Tick(float dt, const StrideInput& in)
{
	if (!probe || dt <= 0.f) { return; }
	jumpT = in.jump ? 0.f : jumpT + dt;
	rollT = in.drop || in.dash ? 0.f : rollT + dt;
	noGrab = std::max(0.f, noGrab - dt);
	t += dt;

	// Contact changes reported by the host.
	const bool native = gait == Gait::Ground || gait == Gait::Slide || gait == Gait::Roll;
	if (gait == Gait::Ride) { }                       // a horse keeps its own feet
	else if (native && !grounded) { offT = 0.f; Enter(Gait::Air); }
	else if (!native && gait != Gait::Swim && !Scripted() && !OnWall() && grounded && vel.z <= 60.f) { Land(in); }
	if (gait == Gait::Air) { offT += dt; }

	// Deep water.
	if (pos.z < in.water - 118.f && gait != Gait::Swim && !OnWall() && !Scripted())
	{
		Emit(Step::Splash, -vel.z);
		vel.z = 0.f; dashed = clouded = lifted = false; kicks = 0;
		Enter(Gait::Swim);
	}

	switch (gait)
	{
	case Gait::Ground: case Gait::Slide: case Gait::Roll: GroundTick(dt, in); break;
	case Gait::Ride: RideTick(dt, Rein(dt, in)); break;
	case Gait::Air: AirTick(dt, in); break;
	case Gait::Climb: ClimbTick(dt, in); break;
	case Gait::Ledge: LedgeTick(dt, in); break;
	case Gait::WallRun: WallRunTick(dt, in); break;
	case Gait::Vault: case Gait::Mantle: case Gait::Swing: Script(dt, in); break;
	case Gait::Dash:
		vel.z = 0.f;
		if (t >= hold)
		{
			if (in.jumpHeld && Has(Ability::CloudWalk) && !clouded) { clouded = true; Enter(Gait::Cloud, Tune().cloudWalkTime); Emit(Step::Cloud); }
			else { vel = Norm(Flat(vel)) * Tune().sprintSpeed; Enter(Gait::Air); }
		}
		else { (void)TryLedge(Norm(Flat(vel)), 30.f); }
		break;
	case Gait::Cloud:
	{
		const Vec3 look = Mat3::From({in.aimPitch, in.aimYaw, 0.f}).x;
		Vec3 want = Len2D(in.move) > 0.2f ? Norm(Flat(in.move)) : YawDir(yaw);
		// Looking up or down bends the flight, whichever way the stick points.
		want.z = look.z * std::max(0.f, Dot(want, Norm(Flat(look), want))) + 0.12f;
		vel = DampV(vel, Norm(want) * Tune().cloudWalkSpeed, 6.f, dt);
		yaw += Wrap180(DirYaw(vel) - yaw) * (1.f - std::exp(-8.f * dt));
		if (!in.jumpHeld || t >= hold) { vel.z = std::max(vel.z, 120.f); Enter(Gait::Air); }
		else if (TryLedge(Norm(Flat(vel)), 20.f)) { break; }
		break;
	}
	case Gait::Hook:
	{
		const Vec3 d = to - pos;
		if (Len(d) < 160.f || t >= hold)
		{
			vel = Norm(Flat(vel), YawDir(yaw)) * 780.f + Vec3(0.f, 0.f, 760.f);
			dashed = clouded = lifted = false;
			Enter(Gait::Air);
		}
		else { vel = DampV(vel, Norm(d) * 2100.f, 9.f, dt); yaw = DirYaw(vel); }
		break;
	}
	case Gait::Swim:
	{
		const Vec3 want = Flat(in.move) * (330.f * in.control);
		vel = DampV(Flat(vel), want, 4.f, dt);
		vel.z = Clamp((in.water - 112.f - pos.z) * 4.f, -260.f, 260.f);
		if (Len2D(vel) > 30.f) { yaw += Wrap180(DirYaw(vel) - yaw) * (1.f - std::exp(-6.f * dt)); }
		grip = std::min(1.f, grip + dt / 6.f);
		const Vec3 ahead = Norm(Flat(in.move), YawDir(yaw));
		if (Len2D(in.move) > 0.2f || in.jumpHeld)
		{
			if (TryLedge(ahead, 40.f)) { break; }
			if (jumpT < 0.12f && TryClimb(ahead)) { jumpT = 9.f; break; }
		}
		if (in.water < -1e8f || pos.z > in.water - 70.f || (grounded && pos.z > in.water - 116.f)) { Enter(grounded ? Gait::Ground : Gait::Air); }
		break;
	}
	default: break;
	}
	fallV = Airborne() ? vel.z : 0.f;
}
} // namespace ab
