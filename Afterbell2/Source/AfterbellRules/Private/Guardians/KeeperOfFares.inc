// The Keeper of Fares. The four fingers of each hand are one lid: modelled half open, they close into the palm and stretch out from there.
struct KeeperOfFaresBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		d.lidOn[0] = Joint::HandL; d.lidOn[1] = Joint::HandR; d.lid = {-1.3f, 0.f, -12.1f}; d.lidAxis = {0.f, 1.f, 0.f}; d.lidTurn = -22.f; d.lidShut = 58.f; d.lidRattle = 0.f;
		// The pans of the beam on his shoulders, and his purse.
		for (const float s : {1.f, -1.f}) { Hang(d, Joint::Chest, {-17.2f, s * 66.5f, 42.f}, 44.f, 0.9f); }
		Hang(d, Joint::Pelvis, {28.f, 15.f, -5.f}, 17.f, 1.2f, {1.f, 0.f, 0.f});
	}

	/** A pan with its three chains, seen from the hook it hangs on. The way down is toward the hand. */
	static void Pan(Builder& b, const Vec3& hook, float drop, float r)
	{
		using A = CoastArms; const Vec3 up(1.f, 0.f, 0.f), c = hook - up * drop;
		A::Hoop(b, Mat::Bronze, hook - up * 0.6f, {0.f, 0.f, 1.f}, 1.3f, 0.32f, 14, 5); A::Turned(b, Mat::Gold, hook - up * 2.6f, up, {{0.02f, -1.2f}, {0.8f, -0.9f}, {1.5f, 0.f}, {0.7f, 0.7f}, {0.02f, 0.9f}}, 12);
		A::Turned(b, Mat::Bronze, c, up, {{0.02f, -r * 0.36f}, {r * 0.42f, -r * 0.33f}, {r * 0.74f, -r * 0.22f}, {r * 0.95f, 0.f}, {r * 1.02f, 0.25f}, {r * 1.02f, 0.75f}, {r * 0.95f, 0.8f}, {r * 0.88f, 0.f}, {r * 0.68f, -r * 0.18f}, {r * 0.38f, -r * 0.28f}, {0.02f, -r * 0.30f}}, 24, 50.f);
		A::Hoop(b, Mat::Gold, c + up * 0.5f, up, r * 1.02f, 0.36f, 24, 4);
		for (int i = 0; i < 3; ++i)
		{
			const float a = (120.f * static_cast<float>(i) + 30.f) * kDeg; const Vec3 d(0.f, std::cos(a), std::sin(a)), from = hook - up * 3.f + d * 0.9f, to = c + up * 0.9f + d * (r * 0.98f), w = Norm(to - from), side = Norm(Cross(w, d)), other = Cross(w, side); const int n = 6; const float step = Dist(from, to) / static_cast<float>(n);
			for (int k = 0; k < n; ++k) { const Vec3 p = from + w * (step * (static_cast<float>(k) + 0.5f)), x = k % 2 ? side : other; std::vector<Vec3> l; for (int q = 0; q <= 6; ++q) { const float e = 60.f * static_cast<float>(q) * kDeg; l.push_back(p + w * (std::cos(e) * step * 0.72f) + x * (std::sin(e) * 0.62f)); } for (int q = 0; q < 6; ++q) { b.Tube(Mat::Bronze, l[static_cast<size_t>(q)], l[static_cast<size_t>(q + 1)], 0.22f, 0.22f, 3, false, false); } }
			b.Ball(Mat::Gold, to, {0.7f, 0.7f, 0.7f}, 6, 4);
		}
	}
	/** One coin with a square hole. */
	static void Coin(Builder& b, Mat m, const Vec3& at, const Vec3& out, float r)
	{
		CoastArms::Turned(b, m, at, out, {{r * 0.24f, -0.2f}, {r, -0.2f}, {r, 0.2f}, {r * 0.84f, 0.2f}, {r * 0.80f, 0.08f}, {r * 0.40f, 0.08f}, {r * 0.24f, 0.2f}, {r * 0.24f, -0.2f}}, 9, 20.f);
	}

	/** The scales, held by the post: a spear when they have to be. */
	static bool Arm(Gear g, Builder& b)
	{
		if (g != Gear::BalanceScales) { return false; }
		using A = CoastArms; const Vec3 zero, X(1.f, 0.f, 0.f), Z(0.f, 0.f, 1.f);
		// The post: grip, rings with the marks of the weights, and a capital that the beam rides in.
		A::Turned(b, Mat::Leather, zero, X, {{1.5f, -14.5f}, {1.75f, -9.f}, {1.55f, -2.f}, {1.7f, 5.f}, {1.8f, 10.f}}, 12); A::Wound(b, Mat::Leather, -14.f, 9.6f, 1.75f, 2.7f);
		A::Turned(b, Mat::Bronze, zero, X, {{0.02f, -21.4f}, {1.f, -21.f}, {1.5f, -20.f}, {1.2f, -19.f}, {2.6f, -18.f}, {3.3f, -16.6f}, {2.8f, -15.2f}, {1.9f, -14.6f}, {2.1f, -14.f}, {1.6f, -13.4f}}, 14);
		A::Turned(b, Mat::Bronze, zero, X, {{1.8f, 9.4f}, {2.9f, 9.8f}, {3.1f, 11.f}, {2.4f, 12.f}, {2.1f, 14.f}, {1.9f, 24.f}, {1.75f, 33.f}, {2.5f, 33.8f}, {2.7f, 35.f}, {2.5f, 36.2f}, {1.7f, 37.f}, {1.6f, 48.f}, {1.7f, 54.f}, {2.6f, 55.4f}, {3.f, 57.f}, {2.4f, 58.6f}, {2.2f, 60.f}, {3.f, 61.f}}, 13);
		for (const float x : {11.f, 35.f, 57.f}) { A::Hoop(b, Mat::Gold, {x, 0.f, 0.f}, X, x < 20.f ? 3.f : 2.75f, 0.4f, 16, 4); } for (int i = 0; i < 8; ++i) { A::Hoop(b, Mat::Gold, {15.5f + 1.9f * static_cast<float>(i), 0.f, 0.f}, X, 2.02f - 0.03f * static_cast<float>(i), i % 4 == 0 ? 0.24f : 0.14f, 10, 3); }
		// A coiled rope of small change at the foot of the capital, for the hand that slips.
		for (int i = 0; i < 6; ++i) { const float a = 60.f * static_cast<float>(i) * kDeg; Coin(b, Mat::Gold, {47.5f + 0.5f * static_cast<float>(i % 2), std::cos(a) * 2.5f, std::sin(a) * 2.5f}, Norm(Vec3(0.25f, std::cos(a), std::sin(a))), 1.5f); }
		// The beam: a long bow that ends in two carp, each with a hook in its mouth.
		{ std::vector<Vec3> l; std::vector<float> h; for (int i = 0; i <= 16; ++i) { const float u = -1.f + static_cast<float>(i) / 8.f; l.push_back({64.6f - 4.6f * u * u + 2.2f * std::pow(std::fabs(u), 6.f), 26.5f * u, 0.f}); h.push_back(2.5f - 1.1f * std::fabs(u)); } A::Ridged(b, Mat::Bronze, l, h, 1.6f); for (Vec3& p : l) { p.x += 0.2f; } for (const float s : {-1.f, 1.f}) { std::vector<Vec3> e; for (size_t i = 0; i < l.size(); i += 4) { e.push_back(l[i] + Vec3(0.f, 0.f, s * 1.5f)); } A::Bent(b, Mat::Gold, e, 0.3f, 0.3f, 5); } }
		for (const float s : {-1.f, 1.f})
		{
			b.Blob(Mat::Bronze, {56.f, s > 0.f ? 24.f : -36.f, -3.6f}, {68.5f, s > 0.f ? 36.f : -24.f, 3.6f}, 1.2f, [s](const Vec3& p)
			{
				const Vec3 q(p.x - 62.4f, p.y * s - 29.f, p.z); const float body = std::sqrt(q.x * q.x / 6.6f + q.y * q.y / 21.f + q.z * q.z / 5.2f), lip = std::sqrt((q.x - 0.6f) * (q.x - 0.6f) + (q.y - 4.6f) * (q.y - 4.6f) * 0.8f + q.z * q.z * 0.6f) - 1.25f, jaw = std::sqrt((q.x + 1.5f) * (q.x + 1.5f) + (q.y - 4.f) * (q.y - 4.f) * 0.7f + q.z * q.z * 0.6f) - 0.95f, fin = std::max(std::fabs(q.z) - 0.35f, std::sqrt((q.x - 2.6f) * (q.x - 2.6f) + (q.y + 1.6f) * (q.y + 1.6f)) - 2.2f);
				const float scales = q.y < 1.f ? 0.16f * std::sin(q.y * 4.2f) * std::sin(std::atan2(q.z, q.x) * 7.f) : 0.f; return std::min({(body - 1.f) * 2.3f + scales, lip, jaw, fin});
			});
			for (const float z : {-1.f, 1.f}) { b.Ball(Mat::Gold, {63.6f, s * 30.8f, z * 1.75f}, {0.75f, 0.75f, 0.5f}, 7, 4); A::Bent(b, Mat::Bronze, {{62.8f, s * 33.8f, z * 0.8f}, {61.6f, s * 35.4f, z * 1.8f}, {59.4f, s * 35.4f, z * 1.9f}}, 0.32f, 0.08f, 5); }
			A::Bent(b, Mat::Steel, {{61.6f, s * 32.6f, 0.f}, {59.6f, s * 32.f, 0.f}, {58.2f, s * 30.6f, 0.f}, {58.f, s * 29.2f, 0.f}, {59.f, s * 28.4f, 0.f}}, 0.4f, 0.3f, 6); Pan(b, {58.4f, s * 30.f, 0.f}, 22.4f, 11.f);
		}
		// In one pan what was paid, in the other what it is weighed against.
		Rng r(23); for (int i = 0; i < 11; ++i) { const float a = 2.4f * static_cast<float>(i), q = 1.9f * std::sqrt(static_cast<float>(i)); Coin(b, i % 4 ? Mat::Bronze : Mat::Gold, {34.6f + 0.1f * static_cast<float>(i % 5) + (1.f - q / 8.f) * 1.9f, 30.f + std::cos(a) * q, std::sin(a) * q}, Norm(Vec3(1.f, r.R(-0.4f, 0.4f), r.R(-0.4f, 0.4f))), 2.f); }
		b.Blob(Mat::Rock, {31.f, -38.f, -7.f}, {43.f, -22.f, 7.f}, 1.5f, [](const Vec3& p) { const Vec3 q(p.x - 36.8f, p.y + 30.f, p.z); return (std::sqrt(q.x * q.x / 17.f + q.y * q.y / 39.f + q.z * q.z / 29.f) - 1.f) * 4.6f + 0.35f * std::sin(p.y * 0.8f + p.z * 0.5f); }); A::Hoop(b, Mat::Rope, {36.8f, -30.f, 0.f}, {0.f, 1.f, 0.f}, 4.75f, 0.42f, 16, 5); A::Bent(b, Mat::Rope, {{33.4f, -35.f, 0.f}, {36.8f, -36.6f, 0.f}, {40.f, -34.f, 0.f}, {41.3f, -30.f, 0.f}, {40.f, -26.f, 0.f}, {36.8f, -23.5f, 0.f}, {33.4f, -25.f, 0.f}}, 0.42f, 0.42f, 5);
		// The needle on its quadrant, and over it the blade that decides.
		A::Turned(b, Mat::Gold, {64.6f, 0.f, 0.f}, Z, {{0.02f, -2.9f}, {1.6f, -2.8f}, {3.2f, -2.2f}, {3.4f, -1.8f}, {3.4f, 1.8f}, {3.2f, 2.2f}, {1.6f, 2.8f}, {0.02f, 2.9f}}, 20);
		A::Hoop(b, Mat::Bronze, {64.6f, 0.f, 0.f}, Z, 8.6f, 0.5f, 16, 5, -62.f, 62.f); for (int i = -4; i <= 4; ++i) { const float a = 13.f * static_cast<float>(i) * kDeg; Rod(b, Mat::Gold, {64.6f + std::cos(a) * 7.4f, std::sin(a) * 7.4f, 0.f}, {64.6f + std::cos(a) * 8.6f, std::sin(a) * 8.6f, 0.f}, 0.16f, 0.16f, 4); }
		{ std::vector<Vec3> l; std::vector<float> h; const float x[8] = {67.f, 71.f, 73.5f, 75.f, 77.f, 80.f, 84.f, 88.f}, w[8] = {1.1f, 0.95f, 1.1f, 2.5f, 2.9f, 2.4f, 1.3f, 0.04f}; for (int i = 0; i < 8; ++i) { l.push_back({x[i], 0.f, 0.f}); h.push_back(w[i]); } A::Ridged(b, Mat::Steel, l, h, 1.05f); }
		return true;
	}
};
