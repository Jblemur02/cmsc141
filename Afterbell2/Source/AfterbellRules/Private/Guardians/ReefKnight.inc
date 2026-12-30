// The Reef Knight. The long chain to the anchor is drawn by the cast. Only the ring and its last links are his.
struct ReefKnightBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// Weed and torn cloth: in front, behind and at both hips.
		Hang(d, Joint::Pelvis, {20.f, 0.f, 2.f}, 44.f, 4.f, {1.f, 0.f, 0.f}, 13.f); Hang(d, Joint::Pelvis, {-20.f, 0.f, 2.f}, 50.f, 4.f, {-1.f, 0.f, 0.f}, 13.f);
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Pelvis, {2.f, s * 23.f, 2.f}, 40.f, 4.f, {0.f, s, 0.f}, 13.f); }
		// The links on the ring round his left shin.
		Below(d, Hang(d, Joint::ShinL, {-14.f, 0.f, -34.f}, 9.f, 0.6f, {-1.f, 0.f, 0.f}), 9.f, 0.6f);
	}

	/** A bough of coral that forks twice and ends in blunt tips. */
	static void Bough(Builder& b, Rng& g, Mat m, const Vec3& from, const Vec3& way, float len, float rad, int more)
	{
		const Vec3 side = Norm(Cross(way, Vec3(g.R(-1.f, 1.f), g.R(-1.f, 1.f), g.R(-1.f, 1.f))), {0.f, 1.f, 0.f}), mid = from + way * (len * 0.5f), end = mid + Norm(way + side * g.R(-0.5f, 0.5f) + Vec3(0.f, 0.f, 0.15f)) * (len * 0.5f); const float tip = rad * (more ? 0.78f : 0.62f);
		b.Limb(m, {{from, rad}, {from + (mid - from) * 0.8f, Lerp(rad, tip, 0.4f)}, {mid + (end - mid) * 0.3f, Lerp(rad, tip, 0.65f)}, {end, tip}}, 6);
		if (!more) { b.Ball(m, end, {rad * 0.70f, rad * 0.70f, rad * 0.70f}, 6, 4); return; }
		const Vec3 on = Norm(end - mid);
		for (const float s : {-1.f, 1.f}) { Bough(b, g, m, s > 0.f ? end : mid + (end - mid) * 0.4f, Norm(on + side * (s * g.R(0.5f, 0.9f)) + Cross(on, side) * g.R(-0.5f, 0.5f)), len * g.R(0.55f, 0.75f), rad * 0.74f, more - 1); }
	}
	/** Barnacle: a little crater. */
	static void Cup(Builder& b, const Vec3& at, const Vec3& out, float r) { CoastArms::Turned(b, Mat::Ivory, at, out, {{r, -0.3f}, {r * 0.85f, r * 0.45f}, {r * 0.55f, r * 0.95f}, {r * 0.36f, r * 0.9f}, {r * 0.22f, r * 0.3f}, {0.02f, r * 0.25f}}, 7, 50.f); }

	/** The pike, whose shaft is his old anchor's, and the shield that a reef has made its bed on. */
	static bool Arm(Gear g, Builder& b)
	{
		using A = CoastArms; const Vec3 zero, X(1.f, 0.f, 0.f), Z(0.f, 0.f, 1.f);
		if (g == Gear::ReefPike)
		{
			b.Limb(Mat::WoodDark, {{{-69.f, 0.f, 0.f}, 2.1f}, {{-46.f, 0.2f, -0.2f}, 2.35f}, {{-20.f, -0.1f, 0.f}, 2.25f}, {{12.f, 0.f, 0.f}, 2.3f}, {{36.f, -0.2f, 0.1f}, 2.2f}, {{62.f, 0.f, 0.f}, 2.3f}}, 12);
			A::Wound(b, Mat::Rope, -15.f, 15.f, 2.3f, 1.7f); A::Wound(b, Mat::Leather, -52.f, -30.f, 2.25f);
			A::Turned(b, Mat::Bronze, zero, X, {{0.05f, -78.f}, {1.0f, -76.f}, {2.6f, -72.f}, {3.2f, -70.f}, {3.2f, -68.4f}, {2.7f, -67.8f}, {2.7f, -63.f}, {3.f, -62.6f}, {3.f, -61.4f}, {2.2f, -61.f}}, 14);
			A::Turned(b, Mat::Bronze, zero, X, {{2.3f, 48.f}, {3.f, 48.4f}, {3.1f, 49.6f}, {2.8f, 50.2f}, {3.f, 58.f}, {3.9f, 60.f}, {4.2f, 62.f}, {3.7f, 64.f}, {3.3f, 66.f}, {4.3f, 68.6f}, {4.4f, 71.4f}, {2.4f, 75.f}}, 16);
			// Three tines forged from one bar. The left one has been broken for a long time.
			{ std::vector<Vec3> l; std::vector<float> h; const float w[8] = {1.7f, 1.5f, 1.4f, 1.35f, 1.3f, 3.3f, 1.9f, 0.05f}, x[8] = {72.f, 80.f, 88.f, 94.f, 98.f, 101.f, 109.f, 118.f}; for (int i = 0; i < 8; ++i) { l.push_back({x[i], 0.f, 0.f}); h.push_back(w[i]); } A::Ridged(b, Mat::Steel, l, h, 1.5f); }
			for (const float s : {-1.f, 1.f})
			{
				A::Bent(b, Mat::Bronze, {{70.f, s * 2.f, 0.f}, {71.f, s * 7.f, 0.f}, {74.f, s * 11.6f, 0.f}, {80.f, s * 13.4f, 0.f}, {84.f, s * 13.6f, 0.f}}, 2.2f, 1.6f, 9);
				std::vector<Vec3> l; std::vector<float> h; const int n = s > 0.f ? 7 : 3; const float w[7] = {1.5f, 1.45f, 1.35f, 1.3f, 2.7f, 1.5f, 0.05f}, x[7] = {82.f, 86.f, 89.f, 91.5f, 94.f, 100.f, 106.5f}; for (int i = 0; i < n; ++i) { l.push_back({x[i], s * (13.6f + 0.03f * (x[i] - 82.f)), 0.f}); h.push_back(w[i]); }
				A::Ridged(b, Mat::Steel, l, h, 1.4f); if (n == 3) { for (const float k : {-0.9f, 0.1f, 0.8f}) { Rod(b, Mat::Steel, {88.4f, -13.7f + k * 0.8f, 0.2f * k}, {90.2f + 1.1f * k * k, -13.8f + k, -0.3f * k}, 0.55f, 0.08f, 5); } }
				A::Turned(b, Mat::Bronze, {82.f, s * 13.55f, 0.f}, X, {{1.5f, -1.4f}, {2.3f, -1.f}, {2.4f, 0.f}, {2.3f, 1.f}, {1.4f, 1.4f}}, 12);
			}
			// The reef on the shaft: one old red growth, dead cups, and weed that is wrapped round it by the water.
			Rng r(11); b.Blob(Mat::Ivory, {22.f, -5.f, -5.f}, {46.f, 5.f, 5.f}, 1.25f, [](const Vec3& p) { const float q = std::hypot(p.y, p.z) - 2.3f - 1.5f * std::sin((p.x - 23.f) / 22.f * kPi) * (0.75f + 0.25f * std::sin(p.x * 0.9f + 2.f * std::atan2(p.z, p.y))) - 0.35f * std::sin(p.x * 2.1f + p.y * 1.7f) * std::sin(p.z * 2.2f + p.x); return std::max(q, std::fabs(p.x - 34.f) - 11.f); });
			for (int i = 0; i < 5; ++i) { const float a = 2.4f * static_cast<float>(i) + 0.5f; const Vec3 d(0.35f, std::cos(a), std::sin(a)); Bough(b, r, i % 3 == 1 ? Mat::Ivory : Mat::WoodRed, Vec3(26.f + 4.2f * static_cast<float>(i), 0.f, 0.f) + d * 1.6f, Norm(d), r.R(5.f, 8.f), 0.95f, 2); }
			for (int i = 0; i < 12; ++i) { const float a = r.R(0.f, 2.f * kPi), x = r.R(-10.f, 60.f); const Vec3 d(0.f, std::cos(a), std::sin(a)); Cup(b, Vec3(x > -12.f && x < 16.f ? x + 30.f : x, 0.f, 0.f) + d * (x > 18.f && x < 50.f ? 3.2f : 2.6f), Norm(d + Vec3(r.R(-0.3f, 0.3f), 0.f, 0.f)), r.R(0.7f, 1.3f)); }
			for (int i = 0; i < 4; ++i) { const float a = 1.7f * static_cast<float>(i) + 0.6f, c = std::cos(a), e = std::sin(a), x = 60.f - 1.5f * static_cast<float>(i), l = 17.f + 5.f * static_cast<float>((i * 3) % 4); b.FineCloth(Mat::Grass, {{x, c * 2.6f, e * 2.6f}, {x - l * 0.3f, c * 4.4f, e * 4.4f}, {x - l * 0.65f, c * 3.6f - e, e * 3.6f + c}, {x - l, c * 5.2f - e * 2.f, e * 5.2f + c * 2.f}}, {0.f, -e, c}, 2.2f); }
			return true;
		}
		if (g != Gear::CoralBuckler) { return false; }
		// A bronze targe: boss, two rings of beading, and a rim that has been hit. Straps behind it.
		A::Turned(b, Mat::Bronze, zero, Z, {{5.6f, 10.2f}, {6.6f, 9.4f}, {10.f, 8.7f}, {15.f, 7.1f}, {20.f, 4.7f}, {23.2f, 2.7f}, {23.8f, 3.4f}, {25.4f, 3.f}, {26.f, 1.4f}, {25.6f, -0.2f}, {24.4f, -0.4f}, {20.f, 2.8f}, {14.f, 5.5f}, {7.f, 7.2f}, {0.02f, 7.6f}}, 44, 30.f);
		A::Hoop(b, Mat::Gold, {0.f, 0.f, 6.5f}, Z, 17.2f, 0.55f, 40, 6); A::Hoop(b, Mat::Gold, {0.f, 0.f, 9.3f}, Z, 7.4f, 0.7f, 28, 6);
		A::Turned(b, Mat::Porcelain, zero, Z, {{5.6f, 9.6f}, {5.3f, 11.6f}, {4.2f, 13.4f}, {2.4f, 14.6f}, {0.02f, 15.f}}, 26, 60.f);
		for (int i = 0; i < 20; ++i) { const float a = 18.f * static_cast<float>(i) * kDeg; b.Ball(Mat::Gold, {std::cos(a) * 24.6f, std::sin(a) * 24.6f, 3.3f}, {0.7f, 0.7f, 0.6f}, 7, 4); }
		for (const float s : {-1.f, 1.f}) { b.FineCloth(Mat::Leather, {{s * 7.f, -9.f, 6.f}, {s * 7.f, -5.f, 0.5f}, {s * 7.f, 0.f, -1.2f}, {s * 7.f, 5.f, 0.5f}, {s * 7.f, 9.f, 6.f}}, X, 3.f); }
		// The reef: a lump of brain coral, shelves, and the boughs that stand out from it. It is worn to be hit with.
		Rng r(41);
		b.Blob(Mat::Ivory, {-21.f, -4.f, 1.f}, {-1.f, 20.f, 15.f}, 1.15f, [](const Vec3& p) { const Vec3 q = p - Vec3(-11.f, 8.f, 6.6f); const float e = std::sqrt(q.x * q.x / 64.f + q.y * q.y / 81.f + q.z * q.z / 30.f); return (e - 1.f) * 5.4f - 0.42f * std::sin(p.x * 1.7f + 2.1f * std::sin(p.y * 0.8f) + p.z) * std::sin(p.y * 1.4f + 1.8f * std::sin(p.x * 0.7f)); });
		for (int i = 0; i < 9; ++i)
		{
			const float a = (40.f * static_cast<float>(i) + r.R(-9.f, 9.f)) * kDeg; const Vec3 d(std::cos(a), std::sin(a), 0.f); if (i == 3) { continue; }
			Bough(b, r, i % 3 == 2 ? Mat::Ivory : Mat::WoodRed, d * 13.f + Vec3(0.f, 0.f, 6.4f), Norm(d + Vec3(0.f, 0.f, 0.42f)), r.R(8.f, 11.5f), i % 3 == 2 ? 1.8f : 1.45f, 2);
		}
		for (int i = 0; i < 14; ++i) { const float a = r.R(-1.6f, 3.6f), q = r.R(9.f, 24.f); Cup(b, {std::cos(a) * q, std::sin(a) * q, 9.7f - q * q * 0.0125f - 0.4f}, Norm(Vec3(std::cos(a) * 0.3f, std::sin(a) * 0.3f, 1.f)), r.R(0.8f, 1.7f)); }
		for (const Vec3& p : {Vec3(15.f, -12.f, 5.f), Vec3(18.f, -6.f, 5.f), Vec3(10.f, -16.f, 5.4f)}) { A::Turned(b, Mat::WoodRed, p, Norm(p + Vec3(0.f, 0.f, 16.f)), {{1.f, -1.f}, {1.6f, 0.4f}, {5.6f, 2.2f}, {6.f, 2.8f}, {5.6f, 3.2f}, {0.02f, 2.6f}}, 13, 30.f); }
		return true;
	}
};
