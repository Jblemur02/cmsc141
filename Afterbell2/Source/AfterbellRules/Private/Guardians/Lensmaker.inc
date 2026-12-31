/** Shapes for the arms of the four of the outer coast: the lance, the pike and shield, the pen and book, and the scales. */
struct CoastArms
{
	/** A turned shape round any axis. `p`: radius and height. Bends sharper than `crease` degrees stay sharp, as a lathe leaves them. */
	static void Turned(Builder& b, Mat m, const Vec3& at, const Vec3& axis, const std::vector<Vec2>& p, int n = 14, float crease = 34.f)
	{
		const Vec3 z = Norm(axis), x = Norm(Cross(Vec3(0.21f, 0.93f, 0.3f), z)), y = Cross(z, x);
		const auto Way = [&](size_t i) { return Norm(Vec3(p[i + 1].y - p[i].y, p[i].x - p[i + 1].x, 0.f)); };
		for (size_t i = 0; i + 1 < p.size();)
		{
			// As many steps as run on smoothly and look the same way along the axis.
			size_t e = i + 1; const Vec3 first = Way(i);
			while (e + 1 < p.size() && Dot(Way(e - 1), Way(e)) > std::cos(crease * kDeg) && Way(e).y * first.y >= 0.f && Way(e).x * first.x >= 0.f) { ++e; }
			std::vector<Vec3> grid;
			for (size_t k = i; k <= e; ++k) { for (int j = 0; j <= n; ++j) { const float a = 2.f * kPi * static_cast<float>(j % n) / static_cast<float>(n); grid.push_back(at + (x * std::cos(a) + y * std::sin(a)) * p[k].x + z * p[k].y); } }
			const bool flat = std::fabs(first.y) < 1e-3f; const float mid = (p[i].y + p[e].y) * 0.5f;
			b.Smoothed(m, grid, n + 1, static_cast<int>(e - i) + 1, at + z * (flat ? mid : mid - (first.y > 0.f ? 4000.f : -4000.f)), flat && first.x < 0.f);
			i = e;
		}
	}
	/** Something bent along a line: points and radii. */
	static void Bent(Builder& b, Mat m, const std::vector<Vec3>& line, float r0, float r1, int n = 8)
	{
		std::vector<Builder::Knot> k; const int last = static_cast<int>(line.size()) - 1, per = last < 2 ? 1 : 5;
		for (int i = 0; i < last; ++i)
		{
			const auto P = [&](int j) { return line[static_cast<size_t>(std::clamp(j, 0, last))]; };
			for (int s = 0; s < per + (i + 1 == last ? 1 : 0); ++s)
			{
				const float t = static_cast<float>(s) / static_cast<float>(per), u = (static_cast<float>(i) + t) / static_cast<float>(last);
				const Vec3 q = (P(i) * 2.f + (P(i + 1) - P(i - 1)) * t + (P(i - 1) * 2.f - P(i) * 5.f + P(i + 1) * 4.f - P(i + 2)) * (t * t) + (P(i) * 3.f - P(i - 1) - P(i + 1) * 3.f + P(i + 2)) * (t * t * t)) * 0.5f;
				k.push_back({q, Lerp(r0, r1, u)});
			}
		}
		b.Limb(m, k, n);
		for (const size_t e : {size_t{0}, k.size() - 1}) { if (k[e].w > 0.35f) { b.Ball(m, k[e].p, {k[e].w, k[e].w, k[e].w}, n, 5); } }
	}
	/** A ring of wire round `axis`. */
	static void Hoop(Builder& b, Mat m, const Vec3& at, const Vec3& axis, float big, float thin, int n = 32, int sides = 8, float a0 = 0.f, float a1 = 360.f)
	{
		const Vec3 z = Norm(axis), x = Norm(Cross(Vec3(0.21f, 0.93f, 0.3f), z)), y = Cross(z, x); std::vector<Builder::Knot> k;
		for (int i = 0; i <= n; ++i) { const float a = Lerp(a0, a1, static_cast<float>(i) / static_cast<float>(n)) * kDeg; k.push_back({at + (x * std::cos(a) + y * std::sin(a)) * big, thin}); }
		if (a1 - a0 > 359.f) { k.push_back(k[1]); k.insert(k.begin(), k[k.size() - 3]); }
		b.Limb(m, k, sides);
	}
	/** A blade with a ridge along its middle: points and half widths, and half as thick as `thick` there. Its flats look along Z. */
	static void Ridged(Builder& b, Mat m, const std::vector<Vec3>& line, const std::vector<float>& half, float thick)
	{
		for (size_t i = 0; i + 1 < line.size(); ++i)
		{
			const auto Side = [&](size_t k) { const Vec3 d = Norm(line[std::min(k + 1, line.size() - 1)] - line[k ? k - 1 : 0]); return Vec3(-d.y, d.x, 0.f); };
			const float most = *std::max_element(half.begin(), half.end()); const Vec3 up0(0.f, 0.f, thick * (0.25f + 0.75f * half[i] / most)), up1(0.f, 0.f, thick * (0.25f + 0.75f * half[i + 1] / most) * (i + 2 == line.size() ? 0.1f : 1.f));
			for (const float s : {-1.f, 1.f}) { for (const float u : {-1.f, 1.f}) { b.Quad(m, line[i] + up0 * u, line[i + 1] + up1 * u, line[i + 1] + Side(i + 1) * (half[i + 1] * s), line[i] + Side(i) * (half[i] * s), {0.f, 0.f, u}); } }
		}
	}
	/** Leather wound round a grip along X, one turn over the edge of the last. */
	static void Wound(Builder& b, Mat m, float x0, float x1, float r, float wide = 2.6f)
	{
		std::vector<Vec2> p{{r * 0.8f, x0}}; for (float x = x0; x < x1 - 0.1f; x += wide) { const float e = std::min(x + wide, x1); p.push_back({r + 0.02f, x + 0.05f}); p.push_back({r + 0.30f, x + 0.35f}); p.push_back({r + 0.22f, e - 0.5f}); p.push_back({r - 0.05f, e}); } p.push_back({r * 0.8f, x1 + 0.05f});
		Turned(b, m, {0.f, 0.f, 0.f}, {1.f, 0.f, 0.f}, p, 12, 80.f);
	}
};

// The Lensmaker. Two shutters stand in front of his glass, shut as modelled.
struct LensmakerBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		d.lidOn[0] = d.lidOn[1] = Joint::Head; d.lid = {18.4f, 18.6f, 14.5f}; d.lidTurn = 112.f; d.lidRattle = 0.f;
		// A plumb line and a spare lens at his belt, then the tails of his coat.
		Hang(d, Joint::Pelvis, {18.f, -15.f, 4.f}, 26.f, 0.7f, {1.f, 0.f, 0.f}, 10.f); Hang(d, Joint::Pelvis, {18.f, 17.f, 4.f}, 20.f, 1.f, {1.f, 0.f, 0.f}, 10.f);
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Pelvis, {-14.f, s * 8.f, 2.f}, 56.f, 3.5f, {-1.f, 0.f, 0.f}, 11.f); }
	}
	/** The lance: a keeper's rod with the glass of a small light in a sunburst, and a pin of glass that the light runs out along. */
	static bool Arm(Gear g, Builder& b)
	{
		if (g != Gear::SunLance) { return false; }
		using A = CoastArms; const Vec3 zero, X(1.f, 0.f, 0.f), Z(0.f, 0.f, 1.f);
		b.Limb(Mat::WoodDark, {{{-90.f, 0.f, 0.f}, 1.7f}, {{-64.f, 0.25f, 0.1f}, 1.95f}, {{-40.f, -0.1f, 0.2f}, 1.85f}, {{-16.f, 0.f, 0.f}, 1.95f}, {{14.f, 0.f, 0.f}, 1.9f}, {{34.f, 0.15f, -0.1f}, 1.85f}, {{52.f, 0.f, 0.f}, 1.95f}, {{67.f, 0.f, 0.f}, 1.8f}}, 12);
		A::Wound(b, Mat::Leather, -15.f, 13.f, 1.95f); A::Wound(b, Mat::Leather, 29.f, 51.f, 1.95f);
		A::Turned(b, Mat::Bronze, zero, X, {{0.05f, -104.f}, {0.5f, -101.f}, {1.5f, -96.f}, {1.7f, -94.6f}, {2.9f, -94.f}, {3.1f, -92.8f}, {2.9f, -91.6f}, {2.2f, -91.2f}, {2.5f, -88.f}, {2.3f, -83.f}, {2.7f, -82.6f}, {2.7f, -81.6f}, {1.9f, -81.2f}}, 14);
		for (const float x : {-52.f, -17.5f, 14.6f, 27.2f, 52.2f}) { A::Turned(b, Mat::Bronze, {x, 0.f, 0.f}, X, {{1.9f, -0.9f}, {2.5f, -0.8f}, {2.7f, 0.f}, {2.5f, 0.8f}, {1.9f, 0.9f}}, 14); }
		// The foot of the glass, turned like a candlestick.
		A::Turned(b, Mat::Gold, zero, X, {{1.9f, 60.f}, {2.6f, 60.2f}, {2.9f, 61.2f}, {2.6f, 62.2f}, {2.1f, 62.8f}, {2.2f, 65.f}, {3.6f, 66.8f}, {4.0f, 68.f}, {3.6f, 69.2f}, {2.2f, 70.4f}, {1.9f, 72.f}, {2.7f, 73.6f}, {0.1f, 75.f}}, 16);
		constexpr float mid = 86.f, r = 10.4f; const Vec3 C(mid, 0.f, 0.f);
		for (const float s : {-1.f, 1.f}) { A::Bent(b, Mat::Gold, {{70.f, s * 1.6f, 0.f}, {72.6f, s * 5.6f, 0.f}, {77.f, s * 9.6f, 0.f}, {83.f, s * 12.3f, 0.f}, {89.f, s * 12.4f, 0.f}}, 1.15f, 0.5f, 8); b.Ball(Mat::Gold, {90.4f, s * 12.2f, 0.f}, {1.1f, 1.1f, 1.1f}, 9, 6); }
		// Ring, and steps of glass on both faces, with the light kept in the middle.
		A::Turned(b, Mat::Gold, C, Z, {{r - 0.5f, -1.5f}, {r + 0.6f, -1.9f}, {r + 1.3f, -1.3f}, {r + 1.6f, 0.f}, {r + 1.3f, 1.3f}, {r + 0.6f, 1.9f}, {r - 0.5f, 1.5f}}, 40, 60.f);
		for (const float s : {-1.f, 1.f})
		{
			std::vector<Vec2> p; for (int i = 0; i < 4; ++i) { const float a = r - 0.3f - 1.75f * static_cast<float>(i); p.push_back({a, 0.45f}); p.push_back({a - 0.12f, 0.9f + 0.28f * static_cast<float>(i)}); p.push_back({a - 1.55f, 1.7f + 0.28f * static_cast<float>(i)}); }
			p.push_back({3.0f, 1.5f}); p.push_back({2.9f, 2.5f}); p.push_back({2.2f, 3.1f}); p.push_back({1.2f, 3.4f}); p.push_back({0.02f, 3.5f}); A::Turned(b, Mat::Ice, C, Z * s, p, 36, 24.f);
			A::Turned(b, Mat::SpiritGold, C, Z * s, {{2.0f, 3.25f}, {1.2f, 3.6f}, {0.02f, 3.7f}}, 18, 60.f);
		}
		for (int i = 0; i < 16; ++i) { const float a = (22.5f * static_cast<float>(i) + 11.25f) * kDeg; for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Bronze, C + Vec3(std::cos(a) * (r + 0.65f), std::sin(a) * (r + 0.65f), s * 1.85f), {0.42f, 0.42f, 0.32f}, 6, 4); } }
		// Rays: straight ones, and between them flames. One has been lost, and one is bent.
		for (int i = 0; i < 16; ++i)
		{
			const float a = (22.5f * static_cast<float>(i) + 11.25f) * kDeg; if (std::cos(a) < -0.75f || std::cos(a) > 0.97f || i == 5) { continue; }
			const Vec3 d(std::cos(a), std::sin(a), 0.f), q(-std::sin(a), std::cos(a), 0.f); const float len = i % 2 ? 6.4f : 9.6f; std::vector<Vec3> l; std::vector<float> h;
			for (int k = 0; k <= 6; ++k) { const float u = static_cast<float>(k) / 6.f; l.push_back(C + d * (r + 1.1f + len * u) + q * ((i % 2 ? 0.75f * std::sin(u * 6.2f) : 0.f) + (i == 10 ? 2.2f * u * u : 0.f))); h.push_back(std::max(0.05f, (i % 2 ? 0.95f : 1.25f) * (1.f - u))); }
			A::Ridged(b, Mat::Gold, l, h, 0.62f);
		}
		// The pin.
		A::Turned(b, Mat::Gold, zero, X, {{1.2f, mid + r + 0.6f}, {2.7f, mid + r + 1.2f}, {3.f, mid + r + 2.4f}, {2.3f, mid + r + 3.6f}, {2.6f, mid + r + 4.6f}, {1.4f, mid + r + 6.f}}, 14);
		{ std::vector<Vec3> l; std::vector<float> h; const float w[9] = {1.5f, 2.9f, 3.3f, 2.9f, 2.5f, 2.2f, 1.8f, 1.2f, 0.05f}; for (int k = 0; k < 9; ++k) { l.push_back({100.f + 49.f * static_cast<float>(k) / 8.f, 0.f, 0.f}); h.push_back(w[k]); } A::Ridged(b, Mat::Mirror, l, h, 1.35f); for (float& v : h) { v *= 0.22f; } l.pop_back(); h.pop_back(); A::Ridged(b, Mat::SpiritGold, l, h, 1.62f); }
		// Strips of an old scarf.
		b.FineCloth(Mat::ClothCream, {{58.f, 1.8f, 0.f}, {56.f, 2.6f, -6.f}, {53.8f, 1.4f, -13.f}, {52.4f, 2.6f, -20.f}, {51.4f, 1.8f, -26.f}}, {1.f, 0.1f, 0.2f}, 4.6f); b.FineCloth(Mat::ClothCream, {{57.f, -1.8f, 0.f}, {58.6f, -2.8f, -5.f}, {59.6f, -1.6f, -11.f}, {59.2f, -2.8f, -17.f}}, {0.9f, 0.3f, -0.1f}, 3.6f); A::Hoop(b, Mat::ClothCream, {57.6f, 0.f, 0.f}, X, 2.1f, 0.75f, 16, 7);
		return true;
	}
};
