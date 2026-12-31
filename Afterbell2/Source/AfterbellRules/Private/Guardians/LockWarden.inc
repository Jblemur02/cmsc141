// The Lock Warden. The gate on his back is two leaves between posts, like those of a canal lock. They swing backwards, away from him,
// and the balance beams on top of them come forward over his shoulders.
struct LockWardenBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// The leaves: hinged at the posts, shut as modelled.
		d.lidOn[0] = d.lidOn[1] = Joint::Back; d.lid = {1.f, 30.f, 24.f}; d.lidTurn = -96.f; d.lidRattle = 0.f;
		// Behind the posts, on irons: the lantern on his left, the vessel that counts the hours on his right.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Back, {-8.f, s * 47.f, 28.f}, 36.f, 0.7f); }
	}

	/** Metal and wood along a line: half widths across `flat` and along it. Four sides make a blade with a ridge, more make a bar with soft edges. */
	static void Sweep(Builder& b, Mat m, const std::vector<Vec3>& line, const std::vector<Vec2>& half, const Vec3& flat, int sides = 4)
	{
		std::vector<Vec3> grid; const int n = static_cast<int>(line.size()); Vec3 mid;
		for (int i = 0; i < n; ++i)
		{
			const size_t k = static_cast<size_t>(i); const Vec3 way = Norm(line[static_cast<size_t>(std::min(i + 1, n - 1))] - line[static_cast<size_t>(std::max(i - 1, 0))]), up = Norm(flat - way * Dot(flat, way)), side = Cross(up, way);
			mid += line[k] * (1.f / static_cast<float>(n));
			for (int s = 0; s <= sides; ++s) { const float a = 360.f / static_cast<float>(sides) * static_cast<float>(s % sides) * kDeg; grid.push_back(line[k] + side * (std::cos(a) * half[k].x) + up * (std::sin(a) * half[k].y)); }
		}
		// Every stretch by itself, or a blade would be shaded like a sausage and a bent one wound the wrong way round.
		const size_t w = static_cast<size_t>(sides) + 1;
		for (size_t i = 0; i + 1 < static_cast<size_t>(n); ++i)
		{
			const Vec3 c = (line[i] + line[i + 1]) * 0.5f;
			for (size_t s = 0; s + 1 < w; ++s) { const Vec3 &p = grid[i * w + s], &q = grid[i * w + s + 1], &r = grid[(i + 1) * w + s + 1], &t = grid[(i + 1) * w + s]; b.Quad(m, p, q, r, t, (p + q + r + t) * 0.25f - c); }
		}
		for (const bool end : {false, true}) { const size_t i = end ? static_cast<size_t>(n) - 1 : 0; const Vec3 out = end ? line[i] - line[i - 1] : line[0] - line[1]; for (size_t s = 0; s + 1 < w; ++s) { b.Tri(m, line[i], grid[i * w + s], grid[i * w + s + 1], out); } }
	}
	/** A hoop of `r` round the X axis at `at`. */
	static void Hoop(Builder& b, Mat m, const Vec3& at, float r, float thick, int n = 24)
	{
		const auto On = [&](int i) { const float a = 360.f / static_cast<float>(n) * static_cast<float>(i) * kDeg; return at + Vec3(0.f, std::cos(a) * r, std::sin(a) * r); };
		for (int i = 0; i < n; ++i) { b.Tube(m, On(i), On(i + 1), thick, thick, 7, false, false); }
	}
	/** A turned shape along X: (x, radius) pairs. */
	static void Turned(Builder& b, Mat m, const std::vector<Vec2>& p, int sides = 12) { for (size_t i = 1; i < p.size(); ++i) { Rod(b, m, {p[i - 1].x, 0.f, 0.f}, {p[i].x, 0.f, 0.f}, p[i - 1].y, p[i].y, sides); } }

	/** The Sluice Fork: the key of his gate. The wheel that raised the paddles is its pommel, one board of the sluice its guard, and three tines grow out of it. */
	static bool Arm(Gear g, Builder& b)
	{
		if (g != Gear::SluiceFork) { return false; }
		// The shaft: a pole that has been in water and in hands for a long time.
		Turned(b, Mat::WoodDark, {{-84.f, 1.7f}, {-60.f, 1.95f}, {-20.f, 1.9f}, {10.f, 1.8f}, {40.f, 1.95f}, {73.f, 2.25f}}, 10);
		for (int i = 0; i < 9; ++i) { const float x = -11.f + 2.5f * static_cast<float>(i); Rod(b, i % 4 == 3 ? Mat::Ink : Mat::Leather, {x, 0.f, 0.f}, {x + 2.7f, 0.f, 0.f}, 2.25f, 2.15f, 10); }
		for (int i = 0; i < 8; ++i) { const float x = -46.f + 1.7f * static_cast<float>(i); Rod(b, Mat::Rope, {x, 0.f, 0.f}, {x + 1.5f, 0.f, 0.f}, 2.5f, 2.5f, 9); }
		for (const float x : {-74.f, -28.f, 26.f, 58.f}) { Turned(b, Mat::Bronze, {{x, 2.2f}, {x + 0.5f, 2.8f}, {x + 2.6f, 2.8f}, {x + 3.1f, 2.2f}}); }
		// The wheel. Its pegs are of wood, as on the big one.
		const Vec3 hub(-88.f, 0.f, 0.f); Hoop(b, Mat::Bronze, hub, 8.6f, 0.95f); Turned(b, Mat::Bronze, {{-92.5f, 0.2f}, {-91.4f, 1.7f}, {-90.f, 1.3f}, {-89.2f, 2.9f}, {-86.6f, 2.9f}, {-85.f, 2.2f}, {-82.f, 2.3f}, {-81.f, 1.8f}});
		for (int i = 0; i < 5; ++i) { const float a = 72.f * static_cast<float>(i) * kDeg, c = a + 14.f * kDeg; const Vec3 in = hub + Vec3(0.f, std::cos(a), std::sin(a)) * 2.4f, half = hub + Vec3(-0.7f, std::cos(c) * 5.6f, std::sin(c) * 5.6f), rim = hub + Vec3(0.f, std::cos(a), std::sin(a)) * 8.4f; Sweep(b, Mat::Bronze, {in, half, rim}, {{0.95f, 0.8f}, {0.7f, 0.6f}, {0.95f, 0.8f}}, {1.f, 0.f, 0.f}, 6); }
		for (int i = 0; i < 8; ++i) { const float a = (22.5f + 45.f * static_cast<float>(i)) * kDeg; const Vec3 o(0.f, std::cos(a), std::sin(a)); Rod(b, Mat::Bronze, hub + o * 8.4f, hub + o * 10.4f, 1.0f, 0.7f, 8); Rod(b, Mat::WoodRed, hub + o * 10.2f, hub + o * 13.f, 0.65f, 0.9f, 8); b.Ball(Mat::WoodRed, hub + o * 13.f, {0.9f, 0.9f, 0.9f}, 8, 4); }
		// The socket, and the board: three planks, no two of a length, held by straps.
		Turned(b, Mat::Bronze, {{66.f, 2.3f}, {67.f, 3.1f}, {72.f, 3.3f}, {76.f, 4.6f}, {78.f, 4.2f}});
		const float foot[3] = {74.4f, 73.2f, 75.f}, head[3] = {90.4f, 91.6f, 89.6f};
		for (int i = 0; i < 3; ++i)
		{
			const float y = 9.1f * static_cast<float>(i - 1); const size_t k = static_cast<size_t>(i);
			Sweep(b, i == 1 ? Mat::WoodDark : Mat::WoodRed, {{foot[k], y, 0.f}, {foot[k] + 0.6f, y, 0.f}, {head[k] - 0.6f, y, 0.f}, {head[k], y, 0.f}}, {{5.4f, 1.3f}, {6.1f, 1.75f}, {6.1f, 1.75f}, {5.4f, 1.3f}}, {0.f, 0.f, 1.f}, 4);
			Plate(b, i == 1 ? Mat::WoodDark : Mat::WoodRed, {(foot[k] + head[k]) * 0.5f, y, 0.f}, {(head[k] - foot[k]) * 0.5f - 0.3f, 4.25f, 1.15f});
		}
		// Water still runs out between them.
		for (const float s : {-1.f, 1.f}) { Sweep(b, Mat::SpiritCyan, {{75.5f, s * 4.55f, 0.f}, {82.f, s * 4.55f, 0.f}, {88.8f, s * 4.55f, 0.f}}, {{0.1f, 1.2f}, {0.35f, 1.35f}, {0.1f, 1.2f}}, {0.f, 0.f, 1.f}, 4); }
		for (const float x : {77.f, 87.4f})
		{
			Plate(b, Mat::Steel, {x, 0.f, 0.f}, {1.35f, 14.1f, 1.9f}); for (const float s : {-1.f, 1.f}) { Rod(b, Mat::Steel, {x - 1.35f, s * 14.1f, 0.f}, {x + 1.35f, s * 14.1f, 0.f}, 1.9f, 1.9f, 10); }
			for (const float y : {-11.f, -7.f, 7.f, 11.f}) { for (const float z : {-1.9f, 1.9f}) { b.Ball(Mat::Bronze, {x, y, z}, {0.85f, 0.85f, 0.55f}, 7, 4); } }
		}
		// The tines: forged from one bar, ridged, each with a barb. The outer ones bend in again like the jaws of a trap.
		const auto Tine = [&b](const std::vector<Vec3>& l, float wide) { std::vector<Vec2> h; const size_t n = l.size(); for (size_t i = 0; i < n; ++i) { const float u = static_cast<float>(i) / static_cast<float>(n - 1); h.push_back({wide * (u < 0.15f ? 0.62f + 2.5f * u : std::pow(std::max(0.f, 1.f - (u - 0.15f) / 0.85f), 0.72f)) + 0.05f, 0.45f * wide * (1.f - 0.8f * u)}); } Sweep(b, Mat::Steel, l, h, {0.f, 0.f, 1.f}); };
		std::vector<Vec3> l; for (int i = 0; i <= 12; ++i) { const float u = static_cast<float>(i) / 12.f; l.push_back({88.f + 58.f * u, 0.f, 0.f}); } Tine(l, 2.7f);
		for (const float s : {-1.f, 1.f})
		{
			l.clear(); for (int i = 0; i <= 14; ++i) { const float u = static_cast<float>(i) / 14.f; l.push_back({88.f + 44.f * u, s * (9.5f + 7.8f * std::sin(std::pow(u, 0.72f) * kPi * 0.78f)), 0.f}); } Tine(l, 2.5f);
			Sweep(b, Mat::Steel, {{126.f, s * 15.5f, 0.f}, {121.f, s * 12.4f, 0.f}, {115.5f, s * 10.4f, 0.f}}, {{1.3f, 0.7f}, {0.9f, 0.5f}, {0.05f, 0.05f}}, {0.f, 0.f, 1.f});
			Sweep(b, Mat::Steel, {{139.f, s * 0.8f, 0.f}, {134.f, s * 3.6f, 0.f}, {128.5f, s * 5.6f, 0.f}}, {{1.4f, 0.7f}, {0.9f, 0.5f}, {0.05f, 0.05f}}, {0.f, 0.f, 1.f});
			// Bronze where each tine leaves the board.
			Rod(b, Mat::Bronze, {88.f, s * 9.6f, 0.f}, {92.5f, s * 11.8f, 0.f}, 2.5f, 1.8f, 9);
		}
		Rod(b, Mat::Bronze, {88.f, 0.f, 0.f}, {93.5f, 0.f, 0.f}, 2.8f, 2.f, 10);
		// Two tallies on a cord, hours that nobody came for, and a rag of weed.
		Rod(b, Mat::Rope, {63.f, 0.f, -1.6f}, {63.4f, 1.f, -8.f}, 0.35f, 0.35f, 5); for (int i = 0; i < 2; ++i) { const float y = 1.f + 1.8f * static_cast<float>(i); Plate(b, i ? Mat::WoodRed : Mat::Ivory, {63.4f + 0.7f * static_cast<float>(i), y, -13.4f - 1.6f * static_cast<float>(i)}, {1.6f, 0.35f, 5.4f}, {0.f, 14.f * static_cast<float>(i), 5.f - 9.f * static_cast<float>(i)}); }
		for (int i = 0; i < 5; ++i) { const float x = 75.f + 2.6f * static_cast<float>(i), len = 9.f + 3.f * static_cast<float>(i * 7 % 4); b.Cloth(Mat::Weeds, {{x, -13.f + static_cast<float>(i) * 0.4f, -1.5f}, {x + 0.6f, -14.6f, -1.6f - len * 0.5f}, {x - 0.5f, -14.2f, -1.6f - len}}, {1.f, 0.f, 0.f}, 1.1f); }
		return true;
	}
};
