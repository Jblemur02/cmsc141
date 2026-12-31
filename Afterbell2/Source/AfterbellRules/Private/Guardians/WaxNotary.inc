// The Wax Notary. Everything he wears has run and set again, so little on him moves: the ends of his stole and the ribbons at his hips.
struct WaxNotaryBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// The stole: both ends in two lengths.
		for (const float s : {-1.f, 1.f}) { Below(d, Hang(d, Joint::Chest, {18.5f, s * 10.4f, 2.f}, 30.f, 3.f, {1.f, 0.f, 0.f}, 11.f), 27.f, 3.f, 11.f); }
		// The ribbons with their seals at his hips.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Pelvis, {17.f, s * 16.f, 4.f}, 40.f, 4.f, {0.8f, s * 0.6f, 0.f}, 11.f); }
	}

	/** A turned shape along X: (x, radius) pairs. */
	static void Turned(Builder& b, Mat m, const std::vector<Vec2>& p, int sides = 14, const Vec3& off = {})
	{
		for (size_t i = 1; i < p.size(); ++i) { b.Tube(m, off + Vec3(p[i - 1].x, 0.f, 0.f), off + Vec3(p[i].x, 0.f, 0.f), p[i - 1].y, p[i].y, sides, false, i == 1 || i + 1 == p.size()); }
	}
	/** One stretch after the other of a slab with bevelled edges: a flat blade with two ground edges, or a frame. `half`: half width and half thickness, `flat`: how much of the width is not ground. */
	static void Slab(Builder& b, Mat m, const std::vector<float>& x, const std::vector<Vec2>& half, float flat)
	{
		const auto Corner = [&](size_t i, int k)
		{
			const float w = half[i].x, t = half[i].y; const float y[6] = {-w, -w * flat, w * flat, w, w * flat, -w * flat}, z[6] = {0.f, t, t, 0.f, -t, -t};
			return Vec3(x[i], y[k % 6], z[k % 6]);
		};
		for (size_t i = 0; i + 1 < x.size(); ++i) { for (int k = 0; k < 6; ++k) { const Vec3 p = Corner(i, k), q = Corner(i, k + 1), r = Corner(i + 1, k + 1), t = Corner(i + 1, k); b.Quad(m, p, q, r, t, Vec3(0.f, (p.y + q.y) * 0.05f, p.z + q.z)); } }
		for (const size_t i : {size_t{0}, x.size() - 1}) { const Vec3 c(x[i], 0.f, 0.f); for (int k = 0; k < 6; ++k) { b.Tri(m, c, Corner(i, k), Corner(i, k + 1), {i ? 1.f : -1.f, 0.f, 0.f}); } }
	}

	/** Wax that ran along X and set: a flat bead round a line. `half`: half width and half thickness at every point. */
	static void Run(Builder& b, Mat m, const std::vector<Vec3>& line, const std::vector<Vec2>& half)
	{
		constexpr int kRound = 8; std::vector<Vec3> grid; constexpr size_t w = kRound + 1; const size_t n = line.size();
		for (size_t i = 0; i < n; ++i) { for (int s = 0; s <= kRound; ++s) { const float a = kPi * 2.f * static_cast<float>(s % kRound) / static_cast<float>(kRound); grid.push_back(line[i] + Vec3(0.f, std::cos(a) * half[i].x, std::sin(a) * half[i].y)); } }
		for (size_t i = 0; i + 1 < n; ++i) { b.Smoothed(m, std::vector<Vec3>(grid.begin() + static_cast<std::ptrdiff_t>(i * w), grid.begin() + static_cast<std::ptrdiff_t>((i + 2) * w)), kRound + 1, 2, (line[i] + line[i + 1]) * 0.5f); }
	}

	/** The Seal Blade: a clerk's sword with a square end instead of a point. His seal is the pommel, and the wax of the last deed still runs down the flat. */
	static bool Arm(Gear g, Builder& b)
	{
		if (g != Gear::SealBlade) { return false; }
		// The blade widens to its end, like a ruler that was sharpened. The ground edges are bright, the flat is ruled in gold.
		{
			std::vector<float> x; std::vector<Vec2> h; for (int i = 0; i <= 12; ++i) { const float u = static_cast<float>(i) / 12.f; x.push_back(10.f + 77.f * u); h.push_back({3.3f + 1.7f * u, 0.85f - 0.2f * u}); }
			x.push_back(89.6f); h.push_back({5.5f, 0.35f}); Slab(b, Mat::Steel, x, h, 0.62f);
		}
		for (const float s : {-1.f, 1.f})
		{
			for (const float y : {-1.f, 1.f}) { b.Box(Mat::Gold, {45.f, y * 2.25f, s * 0.80f}, {33.f, 0.16f, 0.12f}, {0.f, y * 0.65f, 0.f}, false); }
			// What it says on it is an oath. It has been read aloud once.
			for (int i = 0; i < 13; ++i) { const float x = 17.f + 4.6f * static_cast<float>(i); const int k = (i * 5 + (s > 0.f ? 0 : 2)) % 4; if (i % 5 == 4) { b.Ball(Mat::Gold, {x, 0.f, s * 0.80f}, {0.5f, 0.5f, 0.18f}, 8, 5); continue; } b.Box(Mat::Gold, {x, 0.f, s * 0.80f}, {0.18f, 1.25f, 0.13f}, {}, false); b.Box(Mat::Gold, {x + 0.9f, k > 1 ? 0.9f : -0.9f, s * 0.80f}, {0.95f, 0.18f, 0.13f}, {}, false); if (k % 2) { b.Box(Mat::Gold, {x + 0.9f, 0.f, s * 0.80f}, {0.8f, 0.16f, 0.13f}, {0.f, k > 1 ? 40.f : -40.f, 0.f}, false); } }
		}
		// Wax: a sheet round the root of the blade, and runs of it that set on their way to the end.
		Turned(b, Mat::LanternRed, {{9.6f, 3.4f}, {11.4f, 3.7f}, {13.f, 3.1f}}, 14);
		int cold = 0; const float run[8][4] = {{-2.6f, 34.f, 0.85f, 1.f}, {-0.7f, 47.f, 0.75f, 1.f}, {1.2f, 25.f, 0.95f, 1.f}, {2.9f, 58.f, 0.80f, 1.f}, {-2.9f, 52.f, 0.80f, -1.f}, {-1.1f, 28.f, 0.95f, -1.f}, {0.8f, 40.f, 0.75f, -1.f}, {2.7f, 30.f, 0.85f, -1.f}};
		for (const auto& r : run)
		{
			const float z = r[3] * 0.72f; const Mat wax = ++cold % 3 ? Mat::RobeRed : Mat::LanternRed; std::vector<Vec3> l; std::vector<Vec2> h;
			for (int i = 0; i <= 10; ++i)
			{
				// It thins on its way, and the last drop is thick again.
				const float u = 1.f - std::pow(1.f - static_cast<float>(i) / 10.f, 1.7f), drop = std::exp(-(u - 0.93f) * (u - 0.93f) / 0.004f), shut = i == 10 ? 0.15f : 1.f;
				l.push_back({11.f + (r[1] - 11.f) * u, r[0] * (1.f + 0.22f * u) + 0.35f * std::sin(u * 7.f + r[1]), z}); h.push_back({r[2] * (1.f - 0.45f * u + 0.65f * drop) * shut, (0.55f - 0.15f * u + 0.32f * drop) * shut});
			}
			Run(b, wax, l, h);
		}
		// The guard: a bar with two rolled ends, like a scroll that nobody closes.
		Slab(b, Mat::Bronze, {7.2f, 7.9f, 9.9f, 10.6f}, {{6.6f, 1.5f}, {8.4f, 2.1f}, {8.4f, 2.1f}, {6.6f, 1.5f}}, 0.86f);
		for (const float s : {-1.f, 1.f})
		{
			Rod(b, Mat::Bronze, {9.f, s * 9.3f, -2.7f}, {9.f, s * 9.3f, 2.7f}, 1.75f, 1.75f, 14); for (const float z : {-1.f, 1.f}) { Rod(b, Mat::Gold, {9.f, s * 9.3f, z * 2.7f}, {9.f, s * 9.3f, z * 3.2f}, 1.2f, 0.9f, 12); Rod(b, Mat::Ink, {9.f, s * 9.3f, z * 3.2f}, {9.f, s * 9.3f, z * 3.25f}, 0.45f, 0.45f, 8); }
		}
		// The grip: black cord over wood, thicker in the middle.
		Turned(b, Mat::WoodDark, {{-12.f, 1.5f}, {-3.f, 1.85f}, {7.6f, 1.5f}}, 12);
		for (int i = 0; i < 15; ++i) { const float x = -10.6f + 1.16f * static_cast<float>(i), r = 1.78f + 0.3f * (1.f - std::fabs(x + 2.f) / 10.f); Rod(b, i % 5 == 2 ? Mat::RobeRed : Mat::Ink, {x, 0.f, 0.f}, {x + 1.02f, 0.f, 0.f}, r, r, 12); }
		Turned(b, Mat::Bronze, {{5.8f, 1.7f}, {6.2f, 2.4f}, {7.2f, 2.6f}}, 14);
		// The pommel: a hand stamp. The mark in it is cut the wrong way round, and there is always some wax in it.
		Turned(b, Mat::Bronze, {{-10.6f, 1.7f}, {-11.2f, 2.3f}, {-12.f, 1.8f}, {-13.f, 2.4f}, {-14.2f, 4.6f}, {-15.f, 5.f}, {-16.4f, 5.f}, {-17.f, 4.7f}}, 18); Turned(b, Mat::LanternRed, {{-16.6f, 4.3f}, {-17.3f, 4.2f}, {-17.5f, 3.6f}}, 18);
		for (const float s : {-1.f, 1.f}) { b.Box(Mat::Gold, {-17.9f, s * 2.1f, 0.f}, {0.5f, 0.32f, 2.4f}, {}, false); b.Box(Mat::Gold, {-17.9f, 0.f, s * 2.1f}, {0.5f, 2.4f, 0.32f}, {}, false); } b.Box(Mat::Gold, {-18.f, 0.f, 0.f}, {0.5f, 2.9f, 0.34f}, {0.f, 0.f, 45.f}, false);
		for (int i = 0; i < 5; ++i) { const float a = (72.f * static_cast<float>(i) + 20.f) * kDeg, l = 1.6f + 1.1f * static_cast<float>(i * 3 % 4); const Vec3 o(0.f, std::cos(a) * 4.9f, std::sin(a) * 4.9f); Rod(b, Mat::LanternRed, o + Vec3(-16.8f, 0.f, 0.f), o + Vec3(-16.8f + l, 0.f, 0.f), 0.75f, 0.5f, 7); b.Ball(Mat::LanternRed, o + Vec3(-16.8f + l, 0.f, 0.f), {0.9f, 0.75f, 0.75f}, 8, 6); }
		// Two ribbons at the guard, and a small seal on the longer one.
		b.Cloth(Mat::ClothRed, {{8.f, -9.4f, 1.f}, {4.f, -11.4f, -4.f}, {1.f, -11.8f, -12.f}, {0.f, -11.2f, -20.f}, {0.4f, -11.6f, -28.f}}, {0.35f, 0.f, 1.f}, 1.9f); b.Cloth(Mat::ClothRed, {{8.f, -9.4f, 0.f}, {7.f, -12.f, -4.f}, {6.4f, -13.f, -11.f}, {7.f, -12.6f, -19.f}}, {0.7f, 0.f, 1.f}, 1.7f);
		Rod(b, Mat::LanternRed, {0.f, -12.2f, -21.f}, {0.f, -10.6f, -21.f}, 2.1f, 1.9f, 12);
		return true;
	}
};
