// The Copper Herdsman.
struct CopperHerdsmanBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// Three bells on his belt. The middle one is muffled.
		for (const float y : {-15.f, 0.f, 15.f}) { Hang(d, Joint::Pelvis, {21.5f, y, 6.f}, 22.f, 0.8f, {1.f, 0.f, 0.f}, 13.f); }
	}

	/** A bent rod with a joint on every corner, so that nothing gapes. */
	static void Bent(Builder& b, Mat m, const std::vector<Vec3>& line, const std::vector<float>& r, int sides = 10)
	{
		const size_t n = line.size(), w = static_cast<size_t>(sides) + 1; std::vector<Vec3> grid; const Vec3 first = Norm(line[1] - line[0]); Vec3 up = std::fabs(first.z) > 0.9f ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 0.f, 1.f);
		for (size_t i = 0; i < n; ++i)
		{
			const Vec3 way = Norm(line[std::min(i + 1, n - 1)] - line[i ? i - 1 : 0]); up = Norm(up - way * Dot(up, way)); const Vec3 side = Cross(up, way);
			for (int s = 0; s <= sides; ++s) { const float a = kPi * 2.f * static_cast<float>(s % sides) / static_cast<float>(sides); grid.push_back(line[i] + (side * std::cos(a) + up * std::sin(a)) * r[i]); }
		}
		for (size_t i = 0; i + 1 < n; ++i) { b.Smoothed(m, std::vector<Vec3>(grid.begin() + static_cast<std::ptrdiff_t>(i * w), grid.begin() + static_cast<std::ptrdiff_t>((i + 2) * w)), sides + 1, 2, (line[i] + line[i + 1]) * 0.5f); }
		for (const bool end : {false, true}) { const size_t i = end ? n - 1 : 0; const Vec3 out = end ? line[i] - line[i - 1] : line[0] - line[1]; for (size_t s = 0; s + 1 < w; ++s) { b.Tri(m, line[i], grid[i * w + s], grid[i * w + s + 1], out); } }
	}

	/** The Herd Crook: a staff of thorn, and on it the other horn of the lost one for a hook. The bell in it is the one the leaders follow. */
	static bool Arm(Gear g, Builder& b)
	{
		if (g != Gear::HerdCrook) { return false; }
		// The staff: it was a living stem, with a knot wherever a branch was cut.
		std::vector<Vec3> l; std::vector<float> r;
		for (int i = 0; i <= 22; ++i)
		{
			const float u = static_cast<float>(i) / 22.f, x = -90.f + 150.f * u, still = Clamp01((std::fabs(x) - 10.f) / 26.f);  // straight where the hands are
			l.push_back({x, 0.75f * std::sin(x * 0.13f) * still, 0.65f * std::sin(x * 0.097f + 1.f) * still}); r.push_back(1.85f + 0.22f * std::sin(x * 0.31f) + 0.35f * u);
		}
		Bent(b, Mat::Bark, l, r, 9);
		for (const Vec3& k : {Vec3(-66.f, 1.5f, 0.6f), Vec3(-49.f, -1.3f, 0.9f), Vec3(-27.f, 0.8f, -1.6f), Vec3(21.f, -1.6f, 0.4f), Vec3(39.f, 1.2f, 1.2f)}) { b.Ball(Mat::Bark, k, {2.6f, 1.7f, 1.7f}, 9, 6); b.Ball(Mat::DeadBark, {k.x, k.y * 1.75f, k.z * 1.75f}, {1.3f, 0.7f, 0.7f}, 8, 5); }
		// The grip, and a copper foot that has been driven into much hard ground.
		for (int i = 0; i < 12; ++i) { const float x = -12.f + 1.95f * static_cast<float>(i); Rod(b, i % 5 == 4 ? Mat::ClothRed : Mat::Leather, {x, 0.f, 0.f}, {x + 1.8f, 0.f, 0.f}, 2.45f, 2.35f, 10); }
		const float foot[6][2] = {{-86.f, 2.0f}, {-87.f, 2.9f}, {-89.5f, 2.9f}, {-91.f, 2.4f}, {-96.f, 1.5f}, {-101.f, 0.15f}}; for (int i = 0; i < 5; ++i) { Rod(b, Mat::Bronze, {foot[i][0], 0.f, 0.f}, {foot[i + 1][0], 0.f, 0.f}, foot[i][1], foot[i + 1][1], 11); }
		// Rings, one for every year.
		for (const float x : {-78.f, -74.6f, -71.2f, 27.f, 30.2f}) { Rod(b, Mat::Bronze, {x, 0.f, 0.f}, {x + 1.7f, 0.f, 0.f}, 2.75f, 2.75f, 12); }
		// The socket, chased and riveted, and wire over the joint.
		const float cup[8][2] = {{46.f, 2.3f}, {47.f, 3.1f}, {49.f, 3.2f}, {50.f, 2.8f}, {57.f, 3.0f}, {58.f, 3.7f}, {60.5f, 3.8f}, {61.5f, 3.3f}}; for (int i = 0; i < 7; ++i) { Rod(b, Mat::Bronze, {cup[i][0], 0.f, 0.f}, {cup[i + 1][0], 0.f, 0.f}, cup[i][1], cup[i + 1][1], 14); }
		for (int i = 0; i < 6; ++i) { const float a = 60.f * static_cast<float>(i) * kDeg; b.Ball(Mat::Gold, {53.5f, std::cos(a) * 2.95f, std::sin(a) * 2.95f}, {0.6f, 0.6f, 0.6f}, 7, 5); }
		// The horn: it leaves the staff, goes over, and comes back on itself.
		const auto Horn = [](float u) { const float a = (-90.f + 262.f * u) * kDeg, k = 21.f - 6.f * u; return Vec3(62.f + std::cos(a) * k, 21.f + std::sin(a) * k, 1.6f * std::sin(u * 4.2f)); };
		const auto Thick = [](float u) { return 3.15f - 2.35f * std::pow(u, 1.25f); };
		std::vector<Vec3> bone, tip; std::vector<float> br, tr;
		for (int i = 0; i <= 26; ++i) { const float u = static_cast<float>(i) / 26.f; if (i <= 19) { bone.push_back(Horn(u)); br.push_back(Thick(u)); } if (i >= 19) { tip.push_back(Horn(u)); tr.push_back(Thick(u)); } }
		const Vec3 end = Horn(1.f); tip.push_back(end + Vec3(-3.4f, -4.4f, 0.3f)); tr.push_back(0.55f); tip.push_back(end + Vec3(-5.8f, -9.6f, 1.2f)); tr.push_back(0.08f);
		Bent(b, Mat::DeadBark, bone, br, 12); Bent(b, Mat::Ink, tip, tr, 12); Bent(b, Mat::DeadBark, {{58.f, 0.f, 0.f}, Horn(0.f)}, {3.0f, 3.15f}, 12);
		// Growth rings near the root, and a crack that was closed with copper clamps.
		for (int i = 0; i < 9; ++i) { const float u = 0.035f + 0.034f * static_cast<float>(i); const Vec3 p = Horn(u), d = Norm(Horn(u + 0.01f) - p); b.Tube(Mat::DeadBark, p - d * 0.45f, p, Thick(u) * 0.98f, Thick(u) * 1.085f, 12, false, false); b.Tube(Mat::DeadBark, p, p + d * 0.45f, Thick(u) * 1.085f, Thick(u) * 0.98f, 12, false, false); }
		for (const float u : {0.42f, 0.50f, 0.735f}) { const Vec3 p = Horn(u), d = Norm(Horn(u + 0.01f) - p); Rod(b, Mat::Bronze, p - d * 0.9f, p + d * 0.9f, Thick(u) * 1.16f, Thick(u) * 1.14f, 12); }
		// A strip of cloth, so that she would know him from afar.
		{ const Vec3 p = Horn(0.42f); b.Cloth(Mat::ClothRed, {p + Vec3(1.f, 0.f, -2.7f), p + Vec3(-5.f, 0.9f, -3.5f), p + Vec3(-11.f, 0.2f, -2.8f), p + Vec3(-16.f, 1.3f, -3.6f), p + Vec3(-22.f, 0.7f, -2.9f)}, {0.f, 0.95f, 0.3f}, 1.7f); }
		// The bell, on a loop of hide. Lip, shoulder and crown are cast in one, and the clapper is a thorn.
		Bent(b, Mat::Leather, {{81.6f, 21.f, 0.f}, {79.f, 20.6f, 1.3f}, {75.6f, 20.f, 0.4f}, {79.f, 19.6f, -1.3f}, {81.6f, 20.6f, 0.f}}, {0.55f, 0.55f, 0.55f, 0.55f, 0.55f}, 6);
		const float bell[9][2] = {{76.4f, 0.5f}, {75.4f, 1.3f}, {74.2f, 1.5f}, {73.4f, 2.6f}, {71.4f, 3.4f}, {66.5f, 3.9f}, {62.8f, 5.0f}, {61.2f, 6.2f}, {60.2f, 6.1f}}; for (int i = 0; i < 8; ++i) { b.Tube(Mat::Bronze, {bell[i][0], 20.f, 0.f}, {bell[i + 1][0], 20.f, 0.f}, bell[i][1], bell[i + 1][1], 16, false, false); }
		b.Tube(Mat::Ink, {60.25f, 20.f, 0.f}, {60.75f, 20.f, 0.f}, 5.9f, 5.7f, 16, false, true); for (const float x : {71.2f, 64.6f}) { Rod(b, Mat::Gold, {x, 20.f, 0.f}, {x - 0.6f, 20.f, 0.f}, x > 70.f ? 3.6f : 4.55f, x > 70.f ? 3.65f : 4.7f, 16); }
		Rod(b, Mat::DeadBark, {63.f, 20.f, 0.f}, {59.4f, 20.3f, 0.f}, 0.5f, 0.7f, 6); b.Ball(Mat::DeadBark, {58.6f, 20.4f, 0.f}, {1.5f, 1.1f, 1.1f}, 8, 6);
		return true;
	}
};
