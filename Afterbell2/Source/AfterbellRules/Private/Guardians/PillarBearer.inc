// The Pillar Bearer. His hill of stone is skin that follows the chest.
struct PillarBearerBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// The rest of the pillar, on the end of what he strikes with.
		Extra(d, Joint::Grip, Pillar);
		// Two broken chains under the load.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Back, {-14.f, s * 22.f, -34.f}, 26.f, 0.6f, {-1.f, 0.f, 0.f}); }
	}
	/** One column of the causeway along X: drums that sit a little askew on each other, with worn edges. A snapped one ends in a jagged break, a hot one glows in it. `drum` is the length of the shortest. */
	static void Stick(Builder& b, Mat m, float y, float z, float r, float x0, float x1, uint32_t seed, float snap, bool hot, float drum = 11.f)
	{
		constexpr int kCorners = 6, kRound = kCorners * 2;
		Rng g(seed); Vec3 ring[kRound]; Vec3 corner[kCorners];
		for (int i = 0; i < kCorners; ++i) { const float a = (60.f * static_cast<float>(i) + g.R(-7.f, 7.f)) * kDeg; corner[i] = Vec3(0.f, std::cos(a), std::sin(a)) * (r * g.R(0.93f, 1.06f)); }
		for (int i = 0; i < kCorners; ++i) { ring[i * 2] = Mix(corner[i], corner[(i + kCorners - 1) % kCorners], 0.13f); ring[i * 2 + 1] = Mix(corner[i], corner[(i + 1) % kCorners], 0.13f); }
		std::vector<std::array<Vec3, kRound>> rows; float jag[kRound] = {}; for (float& j : jag) { j = g.R(-snap, snap * 0.35f); }
		for (float x = x0; x < x1 - 1.f;)
		{
			float to = x + g.R(drum, drum * 1.9f); if (to > x1 - 8.f) { to = x1; }
			const float s = g.R(0.955f, 1.f), dy = g.R(-0.25f, 0.25f), dz = g.R(-0.25f, 0.25f); const bool last = to >= x1;
			for (int k = 0; k < (last ? 4 : 3); ++k) // the groove to the next one begins its first ring
			{
				std::array<Vec3, kRound> row; const float at = k == 0 ? x : k == 1 ? x + 0.7f : k == 2 ? to - 0.7f : to, wide = s * (k == 0 || k == 3 ? 0.92f : 1.f);
				for (int i = 0; i < kRound; ++i) { row[static_cast<size_t>(i)] = Vec3(at + (last && k > 1 ? jag[i] : 0.f), y + dy, z + dz) + ring[i] * wide; }
				rows.push_back(row);
			}
			x = to;
		}
		for (size_t k = 0; k + 1 < rows.size(); ++k) { for (int i = 0; i < kRound; ++i) { const size_t p = static_cast<size_t>(i), q = static_cast<size_t>((i + 1) % kRound); b.Quad(m, rows[k][p], rows[k][q], rows[k + 1][q], rows[k + 1][p], ring[i] + ring[(i + 1) % kRound]); } }
		for (const float end : {-1.f, 1.f})
		{
			// The end is a hollow, as every column of a causeway has it.
			const std::array<Vec3, kRound>& rim = end > 0.f ? rows.back() : rows.front(); Vec3 mid; for (const Vec3& v : rim) { mid += v * (1.f / static_cast<float>(kRound)); }
			mid.x -= end * (0.5f + 0.4f * snap); const float in = hot && end > 0.f ? 0.72f : 0.5f;
			for (int i = 0; i < kRound; ++i)
			{
				const Vec3 p = rim[static_cast<size_t>(i)], q = rim[static_cast<size_t>((i + 1) % kRound)], u = Mix(mid, p, in), v = Mix(mid, q, in);
				b.Quad(m, p, q, v, u, {end, 0.f, 0.f}); b.Tri(hot && end > 0.f ? Mat::Lava : m, u, v, mid, {end, 0.f, 0.f});
			}
		}
	}
	/** A strap wound round a handle along X. */
	static void Wound(Builder& b, Mat m, float x0, float x1, float r, float pitch, float deep)
	{
		constexpr int kSides = 9; const int n = static_cast<int>((x1 - x0) / pitch * 4.f) + 1; std::vector<Vec3> grid;
		for (int i = 0; i <= n; ++i)
		{
			const float x = Lerp(x0, x1, static_cast<float>(i) / static_cast<float>(n)); const bool end = i == 0 || i == n;
			for (int s = 0; s <= kSides; ++s) { const float turn = static_cast<float>(s % kSides) / static_cast<float>(kSides), w = x / pitch + turn, lap = w - std::floor(w), o = end ? r * 0.8f : r + deep * (lap < 0.86f ? 0.55f + 0.45f * lap : 0.f); grid.push_back({x, std::cos(turn * 2.f * kPi) * o, std::sin(turn * 2.f * kPi) * o}); }
		}
		b.Smoothed(m, grid, kSides + 1, n + 1, {(x0 + x1) * 0.5f, 0.f, 0.f});
	}
	/** A few turns of cord round a handle along X, side by side. */
	static void Corded(Builder& b, float x0, float x1, float r, int turns)
	{
		std::vector<Vec2> l{{r - 0.3f, 0.f}}; const float wide = (x1 - x0) / static_cast<float>(turns);
		for (int i = 0; i < turns; ++i) { const float z = wide * static_cast<float>(i); l.push_back({r + 0.34f, z + wide * 0.35f}); l.push_back({r + 0.30f, z + wide * 0.72f}); l.push_back({i + 1 < turns ? r + 0.04f : r - 0.3f, z + wide}); }
		Turned(b, Mat::Rope, {x0, 0.f, 0.f}, false, l, 10);
	}
	/** A forged hoop with a rolled lip on both edges, its rivets, and the wedges that keep it tight. */
	static void Hoop(Builder& b, float x, float wide, float r, int rivets, int wedges)
	{
		Turned(b, Mat::Bronze, {x, 0.f, 0.f}, false, {{r - 1.8f, 0.f}, {r + 0.5f, 0.4f}, {r, 1.4f}, {r, wide - 1.4f}, {r + 0.5f, wide - 0.4f}, {r - 1.8f, wide}}, 20);
		for (int i = 0; i < rivets; ++i) { const float a = 360.f / static_cast<float>(rivets) * static_cast<float>(i) * kDeg; b.Ball(Mat::Gold, {x + wide * 0.5f, std::cos(a) * r, std::sin(a) * r}, {1.f, 1.f, 1.f}, 6, 4); }
		for (int i = 0; i < wedges; ++i) { const float a = (360.f * static_cast<float>(i) / static_cast<float>(wedges) + 21.f) * kDeg; b.Bevel(Mat::WoodRed, {x + wide * 0.5f + 1.2f, std::cos(a) * (r - 1.9f), std::sin(a) * (r - 1.9f)}, {wide * 0.5f + 2.2f, 1.7f, 0.9f}, {0.f, 0.f, a / kDeg + 90.f}, 0.3f); }
	}
	/** The rest of the pillar he broke his weapon from. Whoever takes the weapon leaves it behind. */
	static void Pillar(Builder& b)
	{
		for (int i = 0; i < 10; ++i) { const float a = (36.f * static_cast<float>(i) + 4.f) * kDeg, in = i % 3 ? 0.f : 1.6f; Stick(b, i % 4 == 1 ? Mat::StoneDark : Mat::Basalt, std::cos(a) * (21.6f - in), std::sin(a) * (21.6f - in), 6.9f, 23.f + 3.f * static_cast<float>(i * 7 % 4), 111.f - 3.4f * static_cast<float>(i * 3 % 5), 40u + static_cast<uint32_t>(i), 2.6f, false); }
		Hoop(b, 39.f, 7.f, 28.4f, 10, 3); Hoop(b, 88.f, 7.f, 28.2f, 10, 4);
		// The heat is deep between them.
		Turned(b, Mat::Lava, {91.f, 0.f, 0.f}, false, {{8.f, 0.f}, {15.f, 0.6f}, {15.f, 1.6f}, {8.f, 2.2f}}, 14);
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear g, Builder& b)
	{
		if (g != Gear::BasaltRam) { return false; }
		// A carrying pole cut by hand, never quite round.
		{
			constexpr int kSides = 9, kRows = 14; std::vector<Vec3> grid; Rng rough(5u); float flat[kSides]; for (float& f : flat) { f = rough.R(-0.16f, 0.12f); }
			for (int i = 0; i <= kRows; ++i) { const float x = -57.f + 80.f * static_cast<float>(i) / static_cast<float>(kRows), knot = std::exp(-(x + 17.f) * (x + 17.f) / 2.6f) * 0.45f; for (int s = 0; s <= kSides; ++s) { const float a = 2.f * kPi * static_cast<float>(s % kSides) / static_cast<float>(kSides), r = 2.75f + 0.003f * (x + 58.f) + flat[s % kSides] + 0.12f * std::sin(x * 0.31f + 2.f * a) + knot * std::max(0.f, std::cos(a - 1.f)); grid.push_back({x, std::cos(a) * r, std::sin(a) * r}); } }
			b.Smoothed(Mat::WoodDark, grid, kSides + 1, kRows + 1, {-20.f, 0.f, 0.f});
		}
		Turned(b, Mat::Bronze, {-65.f, 0.f, 0.f}, false, {{0.01f, 0.f}, {1.6f, 0.4f}, {2.6f, 1.6f}, {2.9f, 3.f}, {3.9f, 3.6f}, {4.1f, 4.6f}, {3.5f, 5.4f}, {3.4f, 9.6f}, {3.8f, 10.2f}, {2.6f, 11.2f}}, 12);
		Wound(b, Mat::Leather, -10.5f, 6.5f, 2.95f, 2.9f, 0.42f); Wound(b, Mat::Leather, -40.5f, -23.5f, 2.95f, 2.9f, 0.42f);
		for (const float x : {-41.4f, -23.2f, -11.4f, 7.f}) { Corded(b, x - 0.9f, x + 0.9f, 3.1f, 2); }
		// Rope and wedges hold the pole in the bundle.
		Turned(b, Mat::Bronze, {9.f, 0.f, 0.f}, false, {{3.f, 0.f}, {4.6f, 0.6f}, {5.6f, 3.4f}, {8.6f, 6.6f}, {9.2f, 7.6f}, {3.f, 8.6f}}, 14);
		// Seven columns of the causeway, the longest in the middle. The break still glows.
		Stick(b, Mat::Basalt, 0.f, 0.f, 9.2f, 14.f, 104.f, 11u, 3.4f, true, 20.f);
		for (int i = 0; i < 6; ++i)
		{
			const float a = (30.f + 60.f * static_cast<float>(i)) * kDeg, l = i % 3 == 0 ? 97.f : i % 3 == 1 ? 86.f : 92.f;
			Stick(b, i == 4 ? Mat::StoneDark : Mat::Basalt, std::cos(a) * 13.4f, std::sin(a) * 13.4f, 7.5f, 18.f + 3.f * static_cast<float>(i % 3), l, 21u + static_cast<uint32_t>(i), 3.2f, i == 1 || i == 5, 20.f);
		}
		Turned(b, Mat::Lava, {82.f, 0.f, 0.f}, false, {{7.f, 0.f}, {10.4f, 0.4f}, {10.4f, 2.6f}, {7.f, 3.f}}, 12);
		Hoop(b, 29.f, 6.4f, 21.6f, 6, 3); Hoop(b, 73.f, 6.4f, 21.6f, 6, 3);
		return true;
	}
};
