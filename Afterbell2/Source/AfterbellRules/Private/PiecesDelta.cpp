// What stands in the arenas of the Orchard, the Mirror Coast and Stillwater while their guardians fight.
#include "Sculpt.h"

namespace ab
{
namespace
{
/** A bent cane with thorns on it, thick end first. */
void DeltaCane(Builder& b, Rng& r, Mat m, const Vec3& a, const Vec3& mid, const Vec3& c, float thick, int links, int thorns)
{
	std::vector<Builder::Knot> path;
	for (int i = 0; i <= links; ++i) { const float t = static_cast<float>(i) / static_cast<float>(links), u = 1.f - t; path.push_back({a * (u * u) + mid * (2.f * u * t) + c * (t * t), thick * (1.f - 0.7f * t)}); }
	for (size_t i = 1; i < path.size(); ++i) { b.Tube(m, path[i - 1].p, path[i].p, path[i - 1].w, path[i].w, 7, false, i + 1 == path.size()); }
	for (int i = 0; i < thorns; ++i)
	{
		const size_t k = 1 + static_cast<size_t>(r.I(links - 1));
		const Vec3 along = Norm(path[k].p - path[k - 1].p), out = Norm(Cross(along, Norm(Vec3(r.R(-1.f, 1.f), r.R(-1.f, 1.f), r.R(-1.f, 1.f)), {0.f, 0.f, 1.f})), {0.f, 0.f, 1.f});
		b.Tube(m, path[k].p, path[k].p + out * (path[k].w + r.R(5.f, 9.f)) - along * 4.f, path[k].w * 0.42f, 0.2f, 5);
	}
}
/** A strip of paper with writing on it. */
void DeltaStrip(Builder& b, Mat m, const Vec3& top, float yaw, float wide, float tall, float sway)
{
	const Vec3 side = YawRight(yaw) * wide, out = YawDir(yaw);
	const Vec3 low = top + out * sway - Vec3(0.f, 0.f, tall);
	for (const float s : {-1.f, 1.f}) { b.Quad(m, top - side + out * (0.2f * s), top + side + out * (0.2f * s), low + side + out * (0.2f * s), low - side + out * (0.2f * s), out * s); }
	for (int i = 0; i < 4; ++i) { const float t = 0.18f + 0.18f * static_cast<float>(i); const Vec3 at = Mix(top, low, t); b.Box(Mat::Ink, at + out * 0.35f, {0.15f, wide * (i % 2 ? 0.45f : 0.62f), 1.4f}, {0.f, yaw, 0.f}, false); }
}

/** A knot of roots that has pulled itself out of the ground, with a heart where the graft was made. */
void DeltaRoot(Builder& b, bool lit)
{
	Rng r(71u);
	const Vec3 heart(0.f, 0.f, 138.f);
	for (int i = 0; i < 7; ++i)
	{
		const float a = 51.4f * static_cast<float>(i) + r.R(-9.f, 9.f);
		const Vec3 foot = YawDir(a) * r.R(56.f, 78.f) - Vec3(0.f, 0.f, 12.f), knee = YawDir(a + 34.f) * r.R(40.f, 52.f) + Vec3(0.f, 0.f, r.R(56.f, 84.f)), neck = heart + YawDir(a + 80.f) * 15.f - Vec3(0.f, 0.f, 12.f);
		DeltaCane(b, r, Mat::DeadBark, foot, knee, neck, r.R(8.f, 12.f), 9, 2);
		const Vec3 tip = heart + YawDir(a + 96.f) * r.R(20.f, 34.f) + Vec3(0.f, 0.f, r.R(48.f, 74.f));
		DeltaCane(b, r, Mat::DeadBark, neck, heart + YawDir(a + 88.f) * 34.f + Vec3(0.f, 0.f, 16.f), tip, 5.f, 7, 1);
		if (i % 2 == 0) { DeltaStrip(b, Mat::PaperDim, Mix(neck, foot, 0.32f) + YawDir(a) * 13.f, a, 5.f, 30.f, 4.f); }
	}
	b.Ball(lit ? Mat::LanternGlow : Mat::Bark, heart, {21.f, 21.f, 27.f}, 20, 14);
	for (int i = 0; i < 5; ++i) { const float a = 72.f * static_cast<float>(i); b.Tube(Mat::DeadBark, heart + YawDir(a) * 12.f - Vec3(0.f, 0.f, 26.f), heart + YawDir(a + 40.f) * 22.f + Vec3(0.f, 0.f, 4.f), 3.2f, 2.4f, 6); b.Tube(Mat::DeadBark, heart + YawDir(a + 40.f) * 22.f + Vec3(0.f, 0.f, 4.f), heart + YawDir(a + 70.f) * 9.f + Vec3(0.f, 0.f, 27.f), 2.4f, 1.2f, 6); }
	b.Boulder(Mat::Earth, {0.f, 0.f, -6.f}, {74.f, 70.f, 16.f}, 5u, 18, 9);
	if (lit) { b.glows.push_back({heart, 900.f, false, false}); }
}

/** A notary's stand. What the seal shows is raised in gilt on the wax: a cut, a stamp or three lines. */
void DeltaSeal(Builder& b, int mark)
{
	Rng r(static_cast<uint32_t>(31 + mark));
	for (int i = 0; i < 3; ++i) { const float a = 60.f + 120.f * static_cast<float>(i); b.Tube(Mat::WoodDark, YawDir(a) * 36.f, YawDir(a) * 6.f + Vec3(0.f, 0.f, 92.f), 3.2f, 2.6f, 8); b.Ball(Mat::Bronze, YawDir(a) * 36.f + Vec3(0.f, 0.f, 3.f), {4.6f, 4.6f, 3.6f}, 10, 6); }
	b.Tube(Mat::Bronze, {0.f, 0.f, 44.f}, {0.f, 0.f, 48.f}, 19.f, 19.f, 20);
	b.Box(Mat::WoodDark, {-3.f, 0.f, 128.f}, {3.f, 37.f, 42.f}, {}, false);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodRed, {-1.f, s * 37.f, 128.f}, {5.f, 3.f, 46.f}, {}, false); b.Ball(Mat::Bronze, {-1.f, s * 37.f, 176.f}, {4.f, 4.f, 5.f}, 10, 7); }
	b.Box(Mat::WoodRed, {-1.f, 0.f, 171.f}, {5.f, 40.f, 3.f}, {}, false);
	b.Box(Mat::PaperDim, {0.8f, 0.f, 128.f}, {0.8f, 32.f, 40.f}, {}, false);
	for (const float s : {-1.f, 1.f}) { DeltaStrip(b, Mat::ClothRed, {3.f, s * 13.f, 104.f}, 0.f, 5.f, 46.f, 3.f); }
	// The wax ran before it set.
	b.Tube(Mat::RobeRed, {2.f, 0.f, 130.f}, {8.f, 0.f, 130.f}, 27.f, 25.f, 30);
	for (int i = 0; i < 12; ++i) { const float a = 30.f * static_cast<float>(i) + r.R(-8.f, 8.f), d = r.R(23.f, 28.f); const Vec3 c(4.f, d * std::sin(a * kDeg), 130.f + d * std::cos(a * kDeg)); b.Ball(Mat::RobeRed, c, {4.f, r.R(4.f, 7.f), r.R(4.f, 7.f)}, 10, 6); }
	for (int i = 0; i < 4; ++i) { const float y = r.R(-20.f, 20.f), z = 108.f - r.R(0.f, 6.f), len = r.R(10.f, 26.f); b.Tube(Mat::RobeRed, {4.f, y, z}, {3.f, y, z - len}, 3.f, 1.8f, 7); b.Ball(Mat::RobeRed, {3.2f, y, z - len}, {2.6f, 2.8f, 3.6f}, 8, 6); }
	const float x = 9.4f;
	if (mark == 0) { b.Box(Mat::Gold, {x, 0.f, 130.f}, {1.6f, 2.6f, 22.f}, {0.f, 0.f, 45.f}, false); b.Box(Mat::Gold, {x, -8.5f, 121.5f}, {1.6f, 8.f, 2.f}, {0.f, 0.f, 45.f}, false); }
	else if (mark == 1) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::Gold, {x, s * 13.f, 130.f}, {1.6f, 2.2f, 15.f}, {}, false); b.Box(Mat::Gold, {x, 0.f, 130.f + s * 13.f}, {1.6f, 15.f, 2.2f}, {}, false); } b.Box(Mat::Gold, {x, 0.f, 130.f}, {1.6f, 5.f, 5.f}, {}, false); }
	else { for (int i = 0; i < 3; ++i) { b.Box(Mat::Gold, {x, i == 2 ? -4.f : 0.f, 140.f - 10.f * static_cast<float>(i)}, {1.6f, i == 2 ? 11.f : 15.f, 2.2f}, {}, false); } }
}

/** The lamp in the middle of the Lensmaker's court: a cage of ribs round a cut glass, on a mast that has been hauled up by hand. */
void DeltaLamp(Builder& b)
{
	b.Tube(Mat::StoneDark, {0.f, 0.f, -10.f}, {0.f, 0.f, 26.f}, 58.f, 52.f, 12, true);
	b.Tube(Mat::Stone, {0.f, 0.f, 26.f}, {0.f, 0.f, 40.f}, 42.f, 36.f, 12);
	for (int i = 0; i < 4; ++i) { const float a = 45.f + 90.f * static_cast<float>(i); b.Tube(Mat::WoodDark, YawDir(a) * 46.f + Vec3(0.f, 0.f, 20.f), YawDir(a) * 11.f + Vec3(0.f, 0.f, 300.f), 6.f, 4.5f, 8); }
	b.Tube(Mat::WoodDark, {0.f, 0.f, 36.f}, {0.f, 0.f, 505.f}, 11.f, 9.f, 14, true);
	for (const float z : {120.f, 210.f, 300.f, 392.f, 470.f}) { b.Tube(Mat::Bronze, {0.f, 0.f, z}, {0.f, 0.f, z + 9.f}, 13.5f, 13.5f, 14); }
	for (int i = 0; i < 8; ++i) { const float z = 330.f + 20.f * static_cast<float>(i); b.Tube(Mat::Bronze, {0.f, i % 2 ? 22.f : -22.f, z}, {0.f, 0.f, z}, 1.6f, 1.6f, 6); }
	const Vec3 eye(0.f, 0.f, 560.f);
	b.Lathe(Mat::Bronze, {0.f, 0.f, 500.f}, {{10.f, 0.f}, {30.f, 6.f}, {38.f, 14.f}, {38.f, 20.f}, {8.f, 20.f}}, 24);
	b.Ball(Mat::LanternGlow, eye, {19.f, 19.f, 26.f}, 18, 12);
	for (int j = 0; j < 7; ++j) { const float z = -32.f + 10.6f * static_cast<float>(j), w = std::sqrt(std::max(0.f, 1.f - z * z / 2300.f)) * 38.f; b.Tube(Mat::Mirror, eye + Vec3(0.f, 0.f, z - 2.4f), eye + Vec3(0.f, 0.f, z + 2.4f), w, w * 0.94f, 24, false, false); }
	for (int i = 0; i < 8; ++i)
	{
		const float a = 45.f * static_cast<float>(i);
		Vec3 was = eye + YawDir(a) * 34.f + Vec3(0.f, 0.f, -42.f);
		for (int j = 1; j <= 6; ++j) { const float t = static_cast<float>(j) / 6.f, z = Lerp(-42.f, 44.f, t); const Vec3 p = eye + YawDir(a) * (34.f + 14.f * std::sin(t * kPi) - 14.f * t) + Vec3(0.f, 0.f, z); b.Tube(Mat::Bronze, was, p, 1.8f, 1.8f, 6); was = p; }
	}
	b.Lathe(Mat::Bronze, {0.f, 0.f, 602.f}, {{34.f, 0.f}, {30.f, 6.f}, {12.f, 14.f}, {5.f, 20.f}, {3.f, 34.f}, {0.2f, 46.f}}, 24);
	b.glows.push_back({eye, 2600.f, false, false});
}

/** A great dish on a cart. It faces -X, towards the lamp, and what it shades lies behind it. */
void DeltaDish(Builder& b)
{
	const Vec3 mid(0.f, 0.f, 136.f);
	std::vector<Vec3> front, back;
	const int cols = 41, rows = 9;
	for (int j = 0; j < rows; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float a = 2.f * kPi * static_cast<float>(i % (cols - 1)) / static_cast<float>(cols - 1), d = static_cast<float>(j) / static_cast<float>(rows - 1), r = 112.f * d;
			front.push_back(mid + Vec3(14.f - 26.f * d * d, r * std::cos(a), r * std::sin(a)));
			back.push_back(mid + Vec3(22.f - 26.f * d * d, r * std::cos(a), r * std::sin(a)));
		}
	}
	b.Smoothed(Mat::Mirror, front, cols, rows, mid + Vec3(400.f, 0.f, 0.f));
	b.Smoothed(Mat::Bronze, back, cols, rows, mid - Vec3(400.f, 0.f, 0.f));
	for (int i = 0; i < 40; ++i)
	{
		const float a = 2.f * kPi * static_cast<float>(i) / 40.f, c = 2.f * kPi * static_cast<float>(i + 1) / 40.f;
		b.Tube(Mat::Gold, mid + Vec3(-8.f, 113.f * std::cos(a), 113.f * std::sin(a)), mid + Vec3(-8.f, 113.f * std::cos(c), 113.f * std::sin(c)), 4.f, 4.f, 7, false, false);
		if (i % 5 == 0) { b.Tube(Mat::WoodDark, mid + Vec3(24.f, 14.f * std::cos(a), 14.f * std::sin(a)), mid + Vec3(0.f, 108.f * std::cos(a), 108.f * std::sin(a)), 4.f, 3.f, 7); }
	}
	b.Tube(Mat::Bronze, mid + Vec3(18.f, 0.f, 0.f), mid + Vec3(34.f, 0.f, 0.f), 17.f, 13.f, 18);
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::WoodDark, {24.f, s * 62.f, 78.f}, {7.f, 6.f, 66.f}, {0.f, 0.f, s * -10.f}, true);
		b.Tube(Mat::WoodDark, {24.f, s * 48.f, 136.f}, mid + Vec3(20.f, 0.f, 0.f), 6.f, 6.f, 8);
		b.Tube(Mat::WoodDark, {30.f, s * 66.f, 26.f}, {96.f, s * 40.f, 26.f}, 6.f, 5.f, 8);
		b.Tube(Mat::WoodDark, {24.f, s * 56.f, 104.f}, {94.f, s * 40.f, 28.f}, 4.5f, 4.5f, 8);
		b.Tube(Mat::WoodRed, {24.f, s * 72.f, 26.f}, {24.f, s * 84.f, 26.f}, 27.f, 27.f, 22);
		b.Tube(Mat::Bronze, {24.f, s * 84.f, 26.f}, {24.f, s * 88.f, 26.f}, 7.f, 6.f, 12);
	}
	b.Tube(Mat::Bronze, {24.f, -72.f, 26.f}, {24.f, 72.f, 26.f}, 3.6f, 3.6f, 8);
	b.Box(Mat::WoodDark, {60.f, 0.f, 26.f}, {6.f, 48.f, 5.f}, {}, false);
	b.Tube(Mat::StoneDark, {92.f, 0.f, 4.f}, {92.f, 0.f, 42.f}, 20.f, 17.f, 9);
}

/** The anchor the Reef Knight is chained to. Its crown points at him. */
void DeltaAnchor(Builder& b)
{
	const Mat3 lean = Mat3::From({-34.f, 0.f, 0.f});
	const auto At = [&lean](float x, float y, float z) { return lean.Apply({x, y, z}) + Vec3(8.f, 0.f, 6.f); };
	b.Tube(Mat::Bronze, At(0.f, 0.f, -8.f), At(0.f, 0.f, 112.f), 8.f, 5.6f, 12);
	b.Tube(Mat::WoodDark, At(0.f, -42.f, 92.f), At(0.f, 42.f, 92.f), 5.5f, 5.5f, 10);
	for (const float s : {-1.f, 1.f})
	{
		Vec3 was = At(0.f, 0.f, -4.f);
		for (int i = 1; i <= 7; ++i) { const float t = static_cast<float>(i) / 7.f; const Vec3 p = At(0.f, s * 54.f * std::sin(t * 1.35f), -4.f + 34.f * t * t); b.Tube(Mat::Bronze, was, p, 7.5f - 3.f * t, 7.3f - 3.f * t, 10); was = p; }
		b.Box(Mat::Bronze, was + Vec3(0.f, s * 1.f, 6.f), {4.f, 9.f, 12.f}, {-34.f, 0.f, s * 24.f}, false);
		b.Ball(Mat::Ivory, At(5.f, s * 20.f, 4.f), {7.f, 8.f, 6.f}, 10, 7); b.Ball(Mat::StoneMoss, At(-4.f, s * 34.f, 12.f), {8.f, 9.f, 6.f}, 10, 7);
	}
	for (int i = 0; i < 24; ++i) { const float a = 15.f * static_cast<float>(i) * kDeg, c = 15.f * static_cast<float>(i + 1) * kDeg; b.Tube(Mat::Bronze, At(0.f, 13.f * std::sin(a), 124.f + 13.f * std::cos(a)), At(0.f, 13.f * std::sin(c), 124.f + 13.f * std::cos(c)), 2.8f, 2.8f, 7, false, false); }
	// Six links from the ring to where his heel is.
	Vec3 ring = At(0.f, 0.f, 137.f);
	for (int i = 0; i < 6; ++i)
	{
		const Vec3 next = ring + Vec3(i < 2 ? 5.f : 10.f, i % 2 ? 2.f : -2.f, std::min(-ring.z * (i < 4 ? 0.42f : 0.2f), 0.f));
		const Vec3 along = Norm(next - ring), side = Norm(Cross(along, i % 2 ? Vec3(0.f, 0.f, 1.f) : Vec3(0.f, 1.f, 0.4f)), {0.f, 1.f, 0.f}) * 4.2f;
		b.Tube(Mat::Bronze, ring + side - along * 3.f, next + side + along * 3.f, 2.f, 2.f, 7); b.Tube(Mat::Bronze, ring - side - along * 3.f, next - side + along * 3.f, 2.f, 2.f, 7);
		b.Tube(Mat::Bronze, ring - side - along * 3.f, ring + side - along * 3.f, 2.f, 2.f, 7); b.Tube(Mat::Bronze, next - side + along * 3.f, next + side + along * 3.f, 2.f, 2.f, 7);
		ring = next;
	}
	b.Boulder(Mat::Sand, {-4.f, 0.f, -8.f}, {60.f, 66.f, 14.f}, 9u, 18, 8);
}

/** A leaf out of the register, bent by its fall. */
void DeltaPage(Builder& b)
{
	const int n = 9;
	const auto At = [](float u, float v) { return Vec3(v * 40.f, u * 28.f, 7.f + 7.f * std::sin(v * 2.4f + 0.5f) + 5.f * u * v); };
	for (int i = 0; i < n; ++i)
	{
		const float v0 = -1.f + 2.f * static_cast<float>(i) / static_cast<float>(n), v1 = -1.f + 2.f * static_cast<float>(i + 1) / static_cast<float>(n);
		for (const float s : {-1.f, 1.f}) { const Vec3 up(0.f, 0.f, 0.2f * s); b.Quad(Mat::PaperDim, At(-1.f, v0) + up, At(1.f, v0) + up, At(1.f, v1) + up, At(-1.f, v1) + up, {0.f, 0.f, s}); }
		if (i == 0 || i == n - 1) { continue; }
		// Column by column, as he writes.
		for (int k = 0; k < 5; ++k)
		{
			const float u = -0.72f + 0.36f * static_cast<float>(k), w = 0.07f;
			if ((i * 5 + k * 3) % 7 == 0) { continue; }
			for (const float s : {-1.f, 1.f}) { const Vec3 up(0.f, 0.f, 0.5f * s); b.Quad(Mat::Ink, At(u - w, v0 + 0.05f) + up, At(u + w, v0 + 0.05f) + up, At(u + w, v1 - 0.05f) + up, At(u - w, v1 - 0.05f) + up, {0.f, 0.f, s}); }
		}
	}
	b.Ball(Mat::RobeRed, At(0.62f, 0.78f) + Vec3(0.f, 0.f, 0.8f), {5.f, 5.f, 1.2f}, 14, 6);
}

/** Low thorns that come up where a windfall broke. */
void DeltaBriar(Builder& b)
{
	Rng r(83u);
	for (int i = 0; i < 22; ++i)
	{
		const float a = 137.5f * static_cast<float>(i), d = 140.f * std::sqrt((static_cast<float>(i) + 0.5f) / 22.f), turn = a + r.R(60.f, 120.f), len = r.R(50.f, 90.f);
		const Vec3 foot = YawDir(a) * d - Vec3(0.f, 0.f, 8.f), tip = foot + YawDir(turn) * len * std::min(1.f, 160.f / (d + len)) + Vec3(0.f, 0.f, r.R(0.f, 10.f));
		DeltaCane(b, r, i % 4 ? Mat::DeadBark : Mat::Bark, foot, Mix(foot, tip, 0.45f) + Vec3(0.f, 0.f, r.R(54.f, 96.f)), tip, r.R(3.4f, 5.2f), 8, 7);
	}
	for (int i = 0; i < 9; ++i) { const float a = r.R(0.f, 360.f); b.Boulder(i % 3 ? Mat::ClothRed : Mat::Bark, YawDir(a) * r.R(4.f, 60.f) + Vec3(0.f, 0.f, 6.f), {r.R(7.f, 14.f), r.R(7.f, 12.f), r.R(5.f, 8.f)}, static_cast<uint32_t>(i) + 40u, 10, 7); }
}

/** New Growth: canes that arch over each other, in leaf and in flower already. */
void DeltaHedge(Builder& b)
{
	Rng r(97u);
	for (int i = 0; i < 26; ++i)
	{
		const float a = 360.f / 26.f * static_cast<float>(i) + r.R(-6.f, 6.f), d = i % 2 ? r.R(120.f, 150.f) : r.R(60.f, 110.f), over = a + r.R(40.f, 100.f);
		const Vec3 foot = YawDir(a) * d - Vec3(0.f, 0.f, 8.f), tip = YawDir(over) * r.R(110.f, 158.f) + Vec3(0.f, 0.f, r.R(18.f, 110.f)), top = Mix(foot, tip, 0.5f) + Vec3(0.f, 0.f, r.R(180.f, 300.f));
		DeltaCane(b, r, Mat::Bark, foot, top, tip, r.R(4.6f, 7.4f), 11, 9);
		for (int k = 0; k < 3; ++k)
		{
			const float t = r.R(0.35f, 0.95f), u = 1.f - t;
			const Vec3 at = foot * (u * u) + top * (2.f * u * t) + tip * (t * t);
			if (k == 0 && i % 3 == 0) { for (int q = 0; q < 5; ++q) { b.Ball(Mat::ClothCream, at + YawDir(72.f * static_cast<float>(q)) * 5.f, {5.f, 5.f, 2.4f}, 7, 5); } b.Ball(Mat::Gold, at + Vec3(0.f, 0.f, 2.f), {2.4f, 2.4f, 2.4f}, 7, 5); continue; }
			Tuft(b, r, at - Vec3(0.f, 0.f, 6.f), 13.f, 17.f, 2);
		}
	}
}

/** The coin a crossing costs. Round, with a square hole. */
void DeltaCoin(Builder& b)
{
	const int n = 28;
	for (int i = 0; i < n; ++i)
	{
		const float a = 2.f * kPi * static_cast<float>(i) / static_cast<float>(n), c = 2.f * kPi * static_cast<float>(i + 1) / static_cast<float>(n);
		const auto Rim = [](float q, float r, float x) { return Vec3(x, r * std::cos(q), r * std::sin(q)); };
		const auto Hole = [](float q, float x) { const float u = std::cos(q), v = std::sin(q), k = 6.5f / std::max(std::fabs(u), std::fabs(v)); return Vec3(x, u * k, v * k); };
		for (const float s : {-1.f, 1.f}) { b.Quad(Mat::Gold, Hole(a, 1.6f * s), Rim(a, 20.f, 1.6f * s), Rim(c, 20.f, 1.6f * s), Hole(c, 1.6f * s), {s, 0.f, 0.f}); b.Quad(Mat::Gold, Rim(a, 20.f, 2.8f * s), Rim(a, 24.f, 2.8f * s), Rim(c, 24.f, 2.8f * s), Rim(c, 20.f, 2.8f * s), {s, 0.f, 0.f}); }
		b.Quad(Mat::Gold, Rim(a, 24.f, -2.8f), Rim(a, 24.f, 2.8f), Rim(c, 24.f, 2.8f), Rim(c, 24.f, -2.8f), Rim((a + c) * 0.5f, 1.f, 0.f));
		b.Quad(Mat::Gold, Hole(a, -1.6f), Hole(a, 1.6f), Hole(c, 1.6f), Hole(c, -1.6f), -Hole((a + c) * 0.5f, 0.f));
	}
	for (const float s : {-1.f, 1.f}) { for (int i = 0; i < 4; ++i) { const float a = 90.f * static_cast<float>(i) * kDeg; b.Ball(Mat::Gold, {2.f * s, 13.5f * std::cos(a), 13.5f * std::sin(a)}, {1.2f, 3.f, 3.f}, 8, 5); } }
}

/** Water that lies over an arena and thins out to nothing at its edge. A thousand across, a little higher in the middle. */
void DeltaTide(Builder& b)
{
	const int cols = 65, rows = 9;
	std::vector<Vec3> grid;
	for (int j = 0; j < rows; ++j) { for (int i = 0; i < cols; ++i) { const float d = static_cast<float>(j) / static_cast<float>(rows - 1), k = Clamp01((1.f - d) / 0.35f); grid.push_back(YawDir(360.f * static_cast<float>(i % (cols - 1)) / static_cast<float>(cols - 1)) * (1000.f * d) + Vec3(0.f, 0.f, 100.f * k * (2.f - k))); } }
	b.Smoothed(Mat::Water, grid, cols, rows, {0.f, 0.f, -9000.f});
}
} // namespace

void AddDeltaPieces(const std::function<void(Piece, const char*, const std::function<void(Builder&)>&)>& put)
{
	put(Piece::RootHeart, "RootHeart", [](Builder& b) { DeltaRoot(b, false); });
	put(Piece::RootLit, "RootLit", [](Builder& b) { DeltaRoot(b, true); });
	put(Piece::SealCut, "SealCut", [](Builder& b) { DeltaSeal(b, 0); });
	put(Piece::SealPress, "SealPress", [](Builder& b) { DeltaSeal(b, 1); });
	put(Piece::SealRead, "SealRead", [](Builder& b) { DeltaSeal(b, 2); });
	put(Piece::SunLamp, "SunLamp", DeltaLamp);
	put(Piece::SunDish, "SunDish", DeltaDish);
	put(Piece::AnchorFoot, "AnchorFoot", DeltaAnchor);
	put(Piece::NamePage, "NamePage", DeltaPage);
	put(Piece::Briar, "Briar", DeltaBriar);
	put(Piece::ThornHedge, "ThornHedge", DeltaHedge);
	put(Piece::FareCoin, "FareCoin", DeltaCoin);
	put(Piece::TideSheet, "TideSheet", DeltaTide);
}
} // namespace ab
