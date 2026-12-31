// The Basket Maker. The lid in her left hand is part of the skin and follows that hand.
struct BasketMakerBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// Her knife and a bundle of split canes, on cords at the rim of the basket.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Pelvis, {4.f, s * 33.f, -4.f}, 26.f, 1.2f, {0.f, s, 0.f}); }
	}

	/** One cane along a line, thinner toward its end. */
	static void Cane(Builder& b, Mat m, const std::vector<Vec3>& line, float r0, float r1, int sides = 6)
	{
		const float n = static_cast<float>(line.size() - 1);
		for (size_t i = 0; i + 1 < line.size(); ++i) { b.Tube(m, line[i], line[i + 1], Lerp(r0, r1, static_cast<float>(i) / n), Lerp(r0, r1, static_cast<float>(i + 1) / n), sides, false, i == 0 || i + 2 == line.size()); }
	}

	/** The Reed Whip: what she wove with. Four canes plaited round a cord, bound where they split, with the hooks of her traps in it. */
	static bool Arm(Gear g, Builder& b)
	{
		if (g != Gear::ReedWhip) { return false; }
		// The grip: a bundle of canes under a binding of cord.
		for (int k = 0; k < 7; ++k)
		{
			const float a = (51.4f * static_cast<float>(k)) * kDeg, y = std::cos(a), z = std::sin(a);
			Cane(b, k % 3 == 1 ? Mat::WoodDark : k % 3 ? Mat::Bark : Mat::Rope, {{-18.5f - 1.4f * static_cast<float>(k * 3 % 5), y * 2.6f, z * 2.6f}, {-13.f, y * 1.5f, z * 1.5f}, {-6.f, y * 1.25f, z * 1.25f}, {4.f, y * 1.2f, z * 1.2f}, {11.f, y * 1.35f, z * 1.35f}}, 0.62f, 0.68f);
		}
		for (int i = 0; i < 13; ++i) { const float x = -11.f + 1.45f * static_cast<float>(i); Rod(b, i % 6 == 5 ? Mat::ClothTeal : Mat::Rope, {x, 0.f, 0.f}, {x + 1.3f, 0.f, 0.f}, 2.15f + 0.12f * static_cast<float>(i % 2), 2.15f + 0.12f * static_cast<float>(i % 2), 10); }
		for (const float x : {-14.6f, 8.6f}) { Rod(b, Mat::Bronze, {x, 0.f, 0.f}, {x + 0.8f, 0.f, 0.f}, 2.2f, 2.75f, 12); Rod(b, Mat::Bronze, {x + 0.8f, 0.f, 0.f}, {x + 2.2f, 0.f, 0.f}, 2.75f, 2.75f, 12); Rod(b, Mat::Bronze, {x + 2.2f, 0.f, 0.f}, {x + 3.f, 0.f, 0.f}, 2.75f, 2.2f, 12); }
		// A strip of her sleeve hangs from it.
		b.Cloth(Mat::ClothBlue, {{-13.f, 0.f, -2.9f}, {-18.f, 0.7f, -4.1f}, {-23.f, 1.5f, -3.6f}, {-28.f, 0.8f, -4.8f}, {-33.f, 1.4f, -4.4f}}, {0.f, 0.95f, 0.3f}, 1.8f);
		// The lash.
		const auto Line = [](float u) { return Vec3(11.f + 128.f * u, 7.f * std::sin(u * 7.5f) * u, -9.f * std::sin(u * 5.f) * u); };
		constexpr int kSteps = 44;
		for (int k = 0; k < 4; ++k)
		{
			std::vector<Vec3> l;
			for (int i = 0; i <= kSteps; ++i)
			{
				// Two pairs that cross each other: a flat plait, not a twist.
				const float u = static_cast<float>(i) / static_cast<float>(kSteps), a = u * 30.f + 1.5708f * static_cast<float>(k), r = 1.75f * (1.f - 0.62f * u);
				l.push_back(Line(u) + Vec3(0.f, std::cos(a) * r, std::sin(2.f * a) * r * 0.62f));
			}
			Cane(b, k == 0 ? Mat::Rope : k == 1 ? Mat::Bark : k == 2 ? Mat::DeadBark : Mat::WoodDark, l, 1.15f, 0.36f);
		}
		// Bindings, and out of every second one a hook. They lie back along the lash and only bite when it is drawn home.
		for (int i = 1; i <= 7; ++i)
		{
			const float u = 0.125f * static_cast<float>(i) - 0.02f, r = 2.35f * (1.f - 0.55f * u); const Vec3 p = Line(u), way = Norm(Line(u + 0.02f) - p);
			for (int k = 0; k < 3; ++k) { const Vec3 q = p + way * (0.95f * static_cast<float>(k)); Rod(b, i % 2 ? Mat::Rope : Mat::Bronze, q, q + way * 0.8f, r, r, 10); }
			if (i % 2) { continue; }
			for (const float s : {-1.f, 1.f})
			{
				const Vec3 out = Norm(Cross(way, Vec3(0.f, 0.f, 1.f))) * s; std::vector<Vec3> l;
				for (int k = 0; k <= 6; ++k) { const float a = 190.f * static_cast<float>(k) / 6.f * kDeg; l.push_back(p + way * (1.f + 3.3f * std::sin(a)) + out * (r - 0.3f + 2.3f * (1.f - std::cos(a)))); }
				Cane(b, Mat::Bronze, l, 0.52f, 0.1f);
			}
		}
		// Every cane ends by itself.
		const Vec3 end = Line(1.f), way = Norm(end - Line(0.97f));
		for (int k = 0; k < 5; ++k)
		{
			const float a = (72.f * static_cast<float>(k) + 20.f) * kDeg, len = 9.f + 2.3f * static_cast<float>(k * 2 % 5); const Vec3 out(0.f, std::cos(a), std::sin(a));
			Cane(b, k % 2 ? Mat::Bark : Mat::Rope, {end - way * 2.f + out * 0.3f, end + way * (len * 0.4f) + out * 0.9f, end + way * (len * 0.75f) + out * 2.3f, end + way * len + out * 4.6f}, 0.42f, 0.08f, 5);
		}
		return true;
	}
};
