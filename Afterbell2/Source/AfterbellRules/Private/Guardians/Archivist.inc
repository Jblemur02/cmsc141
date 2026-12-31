// The Archivist. His case is skin that follows the chest.
struct ArchivistBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// Strips of the register under the case, two more at his belt, and the paper lamp under the eaves at his left.
		const float at[4] = {-20.f, -7.f, 7.f, 20.f}, len[4] = {38.f, 46.f, 42.f, 35.f};
		for (int i = 0; i < 4; ++i) { Hang(d, Joint::Back, {-13.f, at[i], -62.f}, len[i], 5.f, {-1.f, 0.f, 0.f}); }
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Pelvis, {15.f, s * 8.f, 4.f}, 50.f, 5.f, {1.f, 0.f, 0.f}, 9.f); }
		Hang(d, Joint::Back, {20.7f, -38.5f, 47.5f}, 30.f, 1.4f, {1.f, 0.f, 0.f});
	}

	/** How high the open page lies, by how far it is from the gutter, 0 to 1. */
	static float Page(float t) { return 0.5f + 4.6f * std::sqrt(t) * (1.f - 0.62f * t); }

	/** The sabre that was a quill, and the ledger he reads you from. */
	static bool Arm(Gear g, Builder& b)
	{
		using A = CoastArms; const Vec3 zero, X(1.f, 0.f, 0.f), Z(0.f, 0.f, 1.f);
		if (g == Gear::QuillSaber)
		{
			const float len = 86.f, bend = 15.f; const auto On = [len, bend](float u) { return Vec3(11.f + len * u, -bend * u * u, 0.f); }; const auto Way = [len, bend](float u) { return Norm(Vec3(len, -2.f * bend * u, 0.f)); };
			// Grip and pommel: cord over leather, a cap with a seal, and the well he dips it in for a guard.
			A::Turned(b, Mat::Leather, zero, X, {{1.35f, -13.f}, {1.55f, -9.f}, {1.35f, -3.f}, {1.5f, 3.f}, {1.6f, 6.f}}, 12); A::Wound(b, Mat::Ink, -12.f, 5.4f, 1.5f, 2.1f);
			A::Turned(b, Mat::Gold, zero, X, {{0.02f, -17.4f}, {1.4f, -17.f}, {2.2f, -15.8f}, {2.3f, -14.4f}, {1.7f, -13.4f}, {1.9f, -12.8f}, {1.4f, -12.2f}}, 16);
			A::Turned(b, Mat::Porcelain, zero, X, {{1.6f, 5.f}, {2.9f, 5.6f}, {3.8f, 7.2f}, {3.9f, 8.8f}, {3.2f, 10.4f}, {2.4f, 11.f}}, 22, 60.f);
			for (const float x : {6.3f, 9.7f}) { A::Hoop(b, Mat::PorcelainBlue, {x, 0.f, 0.f}, X, 3.44f, 0.22f, 24, 5); }
			for (int i = 0; i < 7; ++i) { const float a = 51.4f * static_cast<float>(i) * kDeg; b.Ball(Mat::PorcelainBlue, {8.f, std::cos(a) * 3.86f, std::sin(a) * 3.86f}, {0.7f, 0.45f, 0.45f}, 7, 5); }
			A::Turned(b, Mat::Gold, zero, X, {{2.4f, 10.8f}, {3.2f, 11.2f}, {3.3f, 12.f}, {2.4f, 12.6f}, {2.f, 14.f}, {1.3f, 14.6f}}, 18);
			A::Bent(b, Mat::Gold, {{7.f, 3.6f, 0.f}, {4.6f, 6.6f, 0.f}, {-1.f, 8.2f, 0.f}, {-8.f, 7.2f, 0.f}, {-13.f, 4.4f, 0.f}, {-15.f, 2.f, 0.f}}, 0.85f, 0.6f, 8); b.Ball(Mat::Gold, {-1.f, 8.3f, 0.f}, {1.3f, 1.1f, 1.1f}, 9, 6);
			// The blade widens into a nib, slit to a hole, and the ink on it has not dried.
			{ std::vector<Vec3> l; std::vector<float> h; const float u[13] = {0.02f, 0.10f, 0.22f, 0.36f, 0.50f, 0.64f, 0.75f, 0.81f, 0.85f, 0.89f, 0.93f, 0.97f, 1.f}, w[13] = {1.5f, 1.6f, 1.55f, 1.5f, 1.42f, 1.32f, 1.2f, 1.35f, 2.1f, 2.35f, 1.6f, 0.7f, 0.04f}; for (int i = 0; i < 13; ++i) { l.push_back(On(u[i])); h.push_back(w[i]); } A::Ridged(b, Mat::Steel, l, h, 0.62f); }
			for (const float s : {-1.f, 1.f})
			{
				A::Bent(b, Mat::Ink, {On(0.87f) + Vec3(0.f, 0.f, s * 0.58f), On(0.92f) + Vec3(0.f, 0.f, s * 0.52f), On(0.985f) + Vec3(0.f, 0.f, s * 0.12f)}, 0.16f, 0.08f, 5); A::Turned(b, Mat::Ink, On(0.868f) + Vec3(0.f, 0.f, s * 0.5f), Z * s, {{0.75f, -0.1f}, {0.72f, 0.2f}, {0.5f, 0.24f}, {0.02f, 0.12f}}, 12);
				A::Bent(b, Mat::Ink, {On(0.905f) + Vec3(0.f, 0.9f, s * 0.36f), On(0.94f) + Vec3(0.f, 0.55f, s * 0.36f), On(0.975f) + Vec3(0.f, 0.1f, s * 0.22f)}, 0.5f, 0.12f, 6);
			}
			// The feather on its back: a shaft, and barb after barb with the splits an old one has.
			{ std::vector<Vec3> l; for (int i = 0; i <= 7; ++i) { const float u = 0.015f + 0.107f * static_cast<float>(i); l.push_back(On(u) + Vec3(0.f, -1.55f, 0.f)); } A::Bent(b, Mat::PaperDim, l, 0.75f, 0.22f, 7); }
			Rng r(17); const int many = 46;
			for (int i = 0; i < many; ++i)
			{
				const float t = static_cast<float>(i) / static_cast<float>(many - 1), u = 0.055f + 0.72f * t, du = 0.0166f; if (i == 13 || i == 14 || i == 29 || i == 38) { continue; }
				const float wide = 11.f * std::pow(std::sin(std::min(1.f, t * 1.05f + 0.07f) * kPi * 0.93f), 0.7f) * r.R(0.86f, 1.04f) + 0.8f, lean = i == 12 || i == 28 || i == 37 ? 0.22f : i == 15 || i == 30 || i == 39 ? -0.10f : 0.f; const Vec3 w = Way(u), out(w.y, -w.x, 0.f), d = Norm(out - w * (0.62f + lean)), root = Vec3(0.f, -1.7f, 0.f), a = On(u) + root, c = On(u + du) + root;
				const Vec3 lift(0.f, 0.f, 0.9f * std::sin(t * 9.f)), a1 = a + d * (wide * 0.55f) + lift, c1 = c + d * (wide * 0.55f) + lift, a2 = a + d * wide + lift * 2.2f, c2 = a2 + w * 0.5f; const Mat m = t < 0.16f || i % 11 == 7 ? Mat::PaperDim : Mat::Ivory;
				for (const float s : {-1.f, 1.f}) { b.Quad(m, a, c, c1, a1, {0.f, 0.f, s}); b.Quad(m, a1, c1, c2, a2, {0.f, 0.f, s}); }
			}
			b.FineCloth(Mat::ClothRed, {{-15.f, 0.f, -1.6f}, {-15.6f, 0.4f, -7.f}, {-15.f, -0.4f, -13.f}, {-16.f, 0.6f, -19.f}}, {1.f, 0.f, 0.f}, 1.8f); return true;
		}
		if (g != Gear::Ledger) { return false; }
		const float tall = 34.f, half = 24.f;
		for (const float s : {-1.f, 1.f})
		{
			// Board, gilded corners, and the leaves: a block that swells out of the gutter, and three that will not lie down.
			b.Bevel(Mat::ClothBlue, {tall * 0.5f, s * (half * 0.5f + 0.6f), -1.2f}, {tall * 0.54f, half * 0.52f, 0.5f}, {0.f, 0.f, 0.f}, 0.3f); b.Bevel(Mat::Leather, {tall * 0.5f, s * 2.6f, -1.25f}, {tall * 0.545f, 2.6f, 0.62f}, {0.f, 0.f, 0.f}, 0.3f);
			for (const float x : {-0.4f, tall + 0.4f}) { const float in = x < 0.f ? 1.f : -1.f; b.Bevel(Mat::Gold, {x + in * 1.4f, s * (half - 1.2f), -1.2f}, {2.2f, 2.4f, 0.72f}, {0.f, 0.f, 0.f}, 0.25f); }
			const int nx = 7, ny = 15; std::vector<Vec3> top, fore, head, foot;
			for (int j = 0; j < ny; ++j) { const float t = static_cast<float>(j) / static_cast<float>(ny - 1); for (int i = 0; i < nx; ++i) { const float x = 0.6f + (tall - 1.2f) * static_cast<float>(i) / static_cast<float>(nx - 1); top.push_back({x, s * t * (half - 1.f), Page(t) + 0.16f * std::sin(x * 0.4f + t * 5.f + s)}); } }
			b.Smoothed(Mat::Ivory, top, nx, ny, {tall * 0.5f, s * half * 0.5f, -300.f});
			for (int q = 0; q < 2; ++q) { for (int i = 0; i < nx; ++i) { const float x = 0.6f + (tall - 1.2f) * static_cast<float>(i) / static_cast<float>(nx - 1); fore.push_back({x, s * (half - 1.f + (q ? 0.9f : 0.f)), q ? -0.8f : Page(1.f) + 0.16f * std::sin(x * 0.4f + 5.f + s)}); } }
			b.Smoothed(Mat::PaperDim, fore, nx, 2, {tall * 0.5f, 0.f, 0.f});
			for (const float x : {0.6f, tall - 0.6f}) { std::vector<Vec3>& e = x < 1.f ? foot : head; for (int q = 0; q < 2; ++q) { for (int j = 0; j < ny; ++j) { const float t = static_cast<float>(j) / static_cast<float>(ny - 1); e.push_back({x, s * t * (half - 1.f), q ? -0.8f : Page(t) + 0.16f * std::sin(x * 0.4f + t * 5.f + s)}); } } b.Smoothed(Mat::PaperDim, e, ny, 2, {tall * 0.5f, s * half * 0.5f, 0.f}); }
			for (int k = 0; k < 3; ++k)
			{
				const float up = 2.4f + 2.6f * static_cast<float>(k) + (s > 0.f ? 1.6f : 0.f), in = 0.93f - 0.05f * static_cast<float>(k); std::vector<Vec3> leaf;
				for (int j = 0; j < 8; ++j) { const float t = static_cast<float>(j) / 7.f; for (int i = 0; i < 4; ++i) { const float x = 0.8f + (tall - 1.6f) * static_cast<float>(i) / 3.f; leaf.push_back({x, s * t * (half - 1.f) * in, Page(t) + 0.1f + up * t * t * (1.f + 0.25f * std::sin(x * 0.16f + static_cast<float>(k)))}); } }
				if (k != 1 || s > 0.f) { b.Smoothed(k == 1 ? Mat::PaperDim : Mat::Ivory, leaf, 4, 8, {0.f, 0.f, -300.f}); b.Smoothed(k == 1 ? Mat::PaperDim : Mat::Ivory, leaf, 4, 8, {0.f, 0.f, -300.f}, true); }
				if (k != 2 || s < 0.f) { continue; }
				// What is written of you stands on the uppermost leaf of the right side.
				Rng r(5); for (int c = 0; c < 7; ++c) { const float t = 0.14f + 0.115f * static_cast<float>(c); float x = tall - 3.4f; const float stop = c == 6 ? tall * 0.55f : 3.4f; while (x > stop) { const float w = r.R(1.f, 3.2f), h = r.R(0.24f, 0.5f); const auto P = [&](float q, float px) { const float v = t + q; return Vec3(px, s * v * (half - 1.f) * in, Page(v) + 0.22f + up * v * v * (1.f + 0.25f * std::sin(px * 0.16f + 2.f))); }; b.Quad(Mat::Ink, P(-h * 0.045f, x), P(h * 0.045f, x), P(h * 0.045f, x - w), P(-h * 0.045f, x - w), Z); x -= w + 0.7f; } }
			}
			if (s < 0.f) { Rng r(9); for (int c = 0; c < 7; ++c) { const float t = 0.16f + 0.11f * static_cast<float>(c); float x = tall - 3.4f; while (x > 4.f) { const float w = r.R(1.f, 3.4f), h = r.R(0.24f, 0.5f), up = 7.6f; const auto P = [&](float q, float px) { const float v = t + q; return Vec3(px, s * v * (half - 1.f) * 0.83f, Page(v) + 0.22f + up * v * v * (1.f + 0.25f * std::sin(px * 0.16f + 2.f))); }; b.Quad(Mat::Ink, P(-h * 0.045f, x), P(h * 0.045f, x), P(h * 0.045f, x - w), P(-h * 0.045f, x - w), Z); x -= w + 0.7f; } } }
		}
		A::Bent(b, Mat::Leather, {{-1.4f, 0.f, -1.7f}, {tall * 0.5f, 0.f, -1.9f}, {tall + 1.4f, 0.f, -1.7f}}, 1.7f, 1.7f, 10); for (const float x : {5.f, 13.f, 21.f, 29.f}) { A::Hoop(b, Mat::Gold, {x, 0.f, -1.8f}, X, 1.72f, 0.34f, 14, 5); }
		b.FineCloth(Mat::ClothRed, {{tall * 0.9f, 0.4f, 1.2f}, {tall * 0.4f, 0.6f, 1.3f}, {-0.6f, 0.8f, 0.9f}, {-4.f, 1.f, -3.f}, {-6.f, 1.4f, -10.f}, {-6.6f, 0.8f, -16.f}}, {0.f, 1.f, 0.f}, 1.8f);
		return true;
	}
};
