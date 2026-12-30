// The Sand Auditor.
struct SandAuditorBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// The tassels at the ends of the abacus, and the sheet of paper over his face.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Head, {12.f, s * 38.f, 20.f}, 25.f, 1.5f); }
		Hang(d, Joint::Head, {17.5f, 0.f, 17.f}, 35.f, 3.f, {1.f, 0.f, 0.f});
		// The ledger that unfolds down his front: three lengths of paper, one below the other.
		Below(d, Below(d, Hang(d, Joint::Pelvis, {21.f, 0.f, 10.f}, 28.f, 4.f, {1.f, 0.f, 0.f}, 22.f), 27.f, 4.f, 25.f), 24.f, 4.5f, 25.f);
	}

	/** A lath of changing width and thickness along a line, with a rounded back. `flat` is the way its broad side looks. */
	static void Lath(Builder& b, Mat m, const std::vector<Vec3>& line, const std::vector<Vec2>& half, const Vec3& flat)
	{
		constexpr int kRound = 10; std::vector<Vec3> grid; const size_t n = line.size();
		for (size_t i = 0; i < n; ++i)
		{
			const Vec3 way = Norm(line[std::min(i + 1, n - 1)] - line[i ? i - 1 : 0]), up = Norm(flat - way * Dot(flat, way)), side = Cross(up, way);
			for (int s = 0; s <= kRound; ++s)
			{
				// A squared oval: a lath has corners, but nobody has ever left them sharp.
				const float a = 36.f * static_cast<float>(s % kRound) * kDeg, c = std::cos(a), e = std::sin(a); const auto Square = [](float v) { return v < 0.f ? -std::pow(-v, 0.6f) : std::pow(v, 0.6f); };
				grid.push_back(line[i] + side * (Square(c) * half[i].x) + up * (Square(e) * half[i].y));
			}
		}
		const size_t w = kRound + 1;
		for (size_t i = 0; i + 1 < n; ++i) { b.Smoothed(m, std::vector<Vec3>(grid.begin() + static_cast<std::ptrdiff_t>(i * w), grid.begin() + static_cast<std::ptrdiff_t>((i + 2) * w)), static_cast<int>(w), 2, (line[i] + line[i + 1]) * 0.5f); }
		for (const bool end : {false, true}) { const size_t i = end ? n - 1 : 0; const Vec3 out = end ? line[i] - line[i - 1] : line[0] - line[1]; for (size_t s = 0; s + 1 < w; ++s) { b.Tri(m, line[i], grid[i * w + s], grid[i * w + s + 1], out); } }
	}

	/** A turned body: rings along a line, smooth across the edges between them. */
	static void Ring(Builder& b, Mat m, const std::vector<Vec3>& line, const std::vector<Vec2>& half)
	{
		constexpr int kRound = 14; const Vec3 way = Norm(line.back() - line.front()), up = Norm(Cross(way, std::fabs(way.z) < 0.9f ? Vec3(0.f, 0.f, 1.f) : Vec3(1.f, 0.f, 0.f))), side = Cross(up, way); std::vector<Vec3> grid;
		for (size_t i = 0; i < line.size(); ++i) { for (int s = 0; s <= kRound; ++s) { const float a = kPi * 2.f * static_cast<float>(s % kRound) / static_cast<float>(kRound); grid.push_back(line[i] + side * (std::cos(a) * half[i].x) + up * (std::sin(a) * half[i].y)); } }
		b.Smoothed(m, grid, kRound + 1, static_cast<int>(line.size()), (line.front() + line.back()) * 0.5f);
	}

	/** The Ledger Bow: two arms of red lath that count their own bending on a wire of beads, and the book of what was paid under the grip. */
	static bool Arm(Gear g, Builder& b)
	{
		if (g != Gear::LedgerBow) { return false; }
		for (const float s : {-1.f, 1.f})
		{
			// The ends must stay where they are: the string is drawn between them.
			const auto Limb = [s](float u) { return Vec3(11.f * std::sin(u * kPi * 0.92f) - 20.f * u * u, s * 84.f * u, 0.f); };
			std::vector<Vec3> back, belly; std::vector<Vec2> wide, thin;
			for (int i = 0; i <= 16; ++i) { const float u = 0.035f + 0.965f * static_cast<float>(i) / 16.f; back.push_back(Limb(u) + Vec3(0.75f, 0.f, 0.f)); belly.push_back(Limb(u) - Vec3(0.55f, 0.f, 0.f)); wide.push_back({2.7f - 1.5f * u, 0.85f - 0.25f * u}); thin.push_back({2.35f - 1.35f * u, 0.75f - 0.25f * u}); }
			Lath(b, Mat::WoodRed, back, wide, {1.f, 0.f, 0.f}); Lath(b, Mat::Bark, belly, thin, {1.f, 0.f, 0.f});
			// Bindings of black silk, and a bronze shoe with a nock.
			for (const float at : {0.10f, 0.205f, 0.795f, 0.90f}) { for (int k = 0; k < 4; ++k) { const float u = at + 0.0125f * static_cast<float>(k); const Vec3 p = Limb(u) + Vec3(0.1f, 0.f, 0.f); Lath(b, k == 3 ? Mat::ClothRed : Mat::Ink, {p, p + Vec3(0.f, s * 0.95f, 0.f)}, {{2.95f - 1.5f * u, 1.75f - 0.4f * u}, {2.95f - 1.5f * u, 1.75f - 0.4f * u}}, {1.f, 0.f, 0.f}); } }
			const Vec3 tip = Limb(1.f); Lath(b, Mat::Bronze, {Limb(0.955f), Limb(0.985f), tip, tip + Vec3(2.8f, s * 2.6f, 0.f), tip + Vec3(6.2f, s * 3.4f, 0.f), tip + Vec3(8.6f, s * 2.2f, 0.f)}, {{1.6f, 1.5f}, {1.75f, 1.6f}, {1.4f, 1.35f}, {1.15f, 1.0f}, {0.8f, 0.7f}, {0.2f, 0.2f}}, {1.f, 0.f, 0.f}); Rod(b, Mat::Bronze, tip + Vec3(-0.4f, 0.f, -2.1f), tip + Vec3(-0.4f, 0.f, 2.1f), 0.55f, 0.55f, 7);
			// The wire on the back of the arm, with its beads. No two arms ever show the same sum.
			std::vector<Vec3> wire; for (int i = 0; i <= 10; ++i) { const float u = 0.24f + 0.055f * static_cast<float>(i); wire.push_back(Limb(u) + Vec3(4.1f, 0.f, 0.f)); }
			for (size_t i = 0; i + 1 < wire.size(); ++i) { Rod(b, Mat::Bronze, wire[i], wire[i + 1], 0.32f, 0.32f, 6); }
			for (const float u : {0.24f, 0.79f}) { const Vec3 p = Limb(u); Rod(b, Mat::Bronze, p + Vec3(1.f, 0.f, 0.f), p + Vec3(4.7f, 0.f, 0.f), 0.75f, 0.5f, 8); b.Ball(Mat::Bronze, p + Vec3(4.7f, 0.f, 0.f), {0.8f, 0.8f, 0.8f}, 8, 6); }
			for (int i = 0; i < 7; ++i)
			{
				const float u = (s > 0.f ? (i < 5 ? 0.285f + 0.048f * static_cast<float>(i) : 0.67f + 0.048f * static_cast<float>(i - 5)) : (i < 2 ? 0.285f + 0.048f * static_cast<float>(i) : 0.53f + 0.048f * static_cast<float>(i - 2))); const Vec3 p = Limb(u) + Vec3(4.1f, 0.f, 0.f), d = Norm(Limb(u + 0.01f) - Limb(u - 0.01f)); const Mat m = i % 3 == 2 ? Mat::WoodDark : Mat::Mask;
				// Turned like a double cone, with a rounded edge.
				const float bead[7][2] = {{-1.75f, 0.9f}, {-1.45f, 1.45f}, {-0.6f, 2.3f}, {0.f, 2.5f}, {0.6f, 2.3f}, {1.45f, 1.45f}, {1.75f, 0.9f}}; std::vector<Vec3> l; std::vector<Vec2> h; for (const auto& q : bead) { l.push_back(p + d * q[0]); h.push_back({q[1], q[1]}); }
				Ring(b, m, l, h);
			}
		}
		// The grip, bound with cord, between two collars.
		Lath(b, Mat::WoodDark, {{0.6f, -7.5f, 0.f}, {0.2f, -3.f, 0.f}, {0.2f, 3.f, 0.f}, {0.6f, 7.5f, 0.f}}, {{2.5f, 2.2f}, {2.3f, 2.6f}, {2.3f, 2.6f}, {2.5f, 2.2f}}, {1.f, 0.f, 0.f});
		for (int i = 0; i < 7; ++i) { const float y = -4.2f + 1.25f * static_cast<float>(i); Lath(b, i % 3 == 1 ? Mat::Ink : Mat::Leather, {{0.2f, y, 0.f}, {0.2f, y + 1.12f, 0.f}}, {{2.6f, 2.95f}, {2.6f, 2.95f}}, {1.f, 0.f, 0.f}); }
		for (const float s : {-1.f, 1.f}) { Lath(b, Mat::Bronze, {{0.4f, s * 5.0f, 0.f}, {0.5f, s * 6.6f, 0.f}}, {{2.9f, 3.1f}, {2.8f, 2.7f}}, {1.f, 0.f, 0.f}); }
		// The rest for the shaft, and over it a small seal.
		Rod(b, Mat::Bronze, {2.6f, 5.8f, -1.6f}, {4.4f, 5.8f, -2.6f}, 0.45f, 0.35f, 6); Rod(b, Mat::Bronze, {2.6f, 5.8f, 1.6f}, {4.4f, 5.8f, 2.6f}, 0.45f, 0.35f, 6);
		// The ledger: pages folded like a fan between two black boards, a red ribbon, and a tassel of knots.
		Rod(b, Mat::ClothRed, {1.f, -7.5f, 0.f}, {2.f, -11.6f, -4.4f}, 0.4f, 0.4f, 6); Rod(b, Mat::ClothRed, {1.f, -7.5f, 0.f}, {2.f, -9.4f, -4.8f}, 0.4f, 0.4f, 6);
		for (int i = 0; i < 10; ++i)
		{
			const float t = static_cast<float>(i) / 9.f; const bool board = i == 0 || i == 9; const Vec3 c(2.f, -14.2f + 7.6f * t, -12.2f - 1.8f * std::sin(t * kPi)); const Rot lean{board ? 0.f : i % 2 ? 4.f : -4.f, 0.f, -7.f + 14.f * t};
			Plate(b, board ? Mat::Ink : Mat::Ivory, c, {board ? 4.6f : 4.1f, board ? 0.42f : 0.16f, board ? 7.4f : 6.9f}, lean);
		}
		for (const float z : {-8.6f, -15.8f}) { Plate(b, Mat::ClothRed, {2.f, -10.4f, z}, {4.75f, 4.7f, 0.35f}); }
		for (const float x : {-1.8f, 5.8f}) { for (const float z : {-6.f, -18.4f}) { Plate(b, Mat::Bronze, {x, -14.6f, z}, {0.95f, 0.35f, 1.0f}); } }
		Rod(b, Mat::ClothRed, {2.f, -10.4f, -20.4f}, {2.f, -10.4f, -24.f}, 0.3f, 0.3f, 5); b.Ball(Mat::Mask, {2.f, -10.4f, -25.f}, {1.3f, 1.3f, 1.1f}, 9, 6); b.Ball(Mat::WoodDark, {2.f, -10.4f, -27.f}, {1.6f, 1.6f, 1.2f}, 9, 6); for (int i = 0; i < 9; ++i) { const float a = 40.f * static_cast<float>(i) * kDeg, k = i ? 1.f : 0.f; const Vec3 out(std::cos(a) * k, std::sin(a) * k, 0.f); Rod(b, Mat::ClothRed, Vec3(2.f, -10.4f, -27.6f) + out * 0.5f, Vec3(2.f, -10.4f, -31.f) + out * 1.15f, 0.42f, 0.5f, 5); Rod(b, Mat::ClothRed, Vec3(2.f, -10.4f, -31.f) + out * 1.15f, Vec3(2.f, -10.4f, -35.f - 0.35f * static_cast<float>(i * 5 % 4)) + out * 1.45f, 0.5f, 0.28f, 5); }
		return true;
	}
};
