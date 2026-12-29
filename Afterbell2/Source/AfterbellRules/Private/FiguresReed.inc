// Part of FigureParts.cpp: the six weapons of the delta, the expanse and the march, and the six who carried them.

/** A six-sided stick of basalt, the way it breaks out of a cliff. */
void Hex(Builder& b, Mat m, const Vec3& a, const Vec3& c, float r) { b.Tube(m, a, c, r, r, 6, false, true); }
/** Wickerwork over a stack of rings: a dark skin, upright canes and bands that run over and under them. */
void Wicker(Builder& b, const std::vector<Ring>& rings, int canes, float step, float thick, Mat skin = Mat::Bark, Mat cane = Mat::Rope)
{
	Loft(b, skin, rings, canes);
	const auto At = [&](float a, float z, float out) { const float x = Across(rings, z, true) + out, y = Across(rings, z, false) + out; return Vec3(rings[0].cx + std::cos(a * kDeg) * x, rings[0].cy + std::sin(a * kDeg) * y, z); };
	const float lo = std::min(rings.front().z, rings.back().z), hi = std::max(rings.front().z, rings.back().z), turn = 360.f / static_cast<float>(canes);
	for (int i = 0; i < canes; ++i)
	{
		for (size_t r = 0; r + 1 < rings.size(); ++r) { Rod(b, cane, At(turn * static_cast<float>(i), rings[r].z, thick * 0.3f), At(turn * static_cast<float>(i), rings[r + 1].z, thick * 0.3f), thick * 0.7f, thick * 0.7f, 4); }
	}
	int row = 0;
	for (float z = lo + step * 0.5f; z < hi; z += step, ++row)
	{
		for (int i = 0; i < canes; ++i) { const float a = turn * static_cast<float>(i); Rod(b, row % 3 == 2 ? Mat::StoneMoss : cane, At(a, z, (i + row) % 2 ? thick : -thick * 0.2f), At(a + turn, z, (i + row) % 2 ? -thick * 0.2f : thick), thick, thick, 4); }
	}
}

/** True when the weapon has a model here. */
bool ReedGear(Gear g, Builder& b)
{
	switch (g)
	{
	case Gear::SluiceFork:
		// A gate key with teeth: the handwheel that raised the boards still sits on its foot.
		Shaft(b, Mat::WoodDark, -86.f, 74.f, 1.9f);
		for (int i = 0; i < 16; ++i) { const float a = 22.5f * static_cast<float>(i) * kDeg, c = a + 22.5f * kDeg; Rod(b, Mat::Bronze, {-88.f, std::cos(a) * 9.f, std::sin(a) * 9.f}, {-88.f, std::cos(c) * 9.f, std::sin(c) * 9.f}, 1.1f, 1.1f, 6); }
		for (int i = 0; i < 4; ++i) { const float a = 90.f * static_cast<float>(i) * kDeg; Rod(b, Mat::Bronze, {-88.f, 0.f, 0.f}, {-88.f, std::cos(a) * 9.f, std::sin(a) * 9.f}, 0.9f, 0.7f, 6); }
		b.Ball(Mat::Bronze, {-88.f, 0.f, 0.f}, {2.8f, 2.8f, 2.8f}, 10, 7);
		// The board of the gate, bound with bronze.
		for (int i = -1; i < 2; ++i) { Plate(b, i ? Mat::WoodRed : Mat::WoodDark, {82.f, 9.f * static_cast<float>(i), 0.f}, {8.f, 4.3f, 1.3f}); }
		for (const float x : {75.f, 89.f}) { Plate(b, Mat::Bronze, {x, 0.f, 0.f}, {1.5f, 14.f, 1.9f}); }
		for (const float s : {-1.f, 1.f}) { for (const float x : {75.f, 89.f}) { b.Ball(Mat::Gold, {x, s * 11.f, 2.f}, {1.f, 1.f, 0.7f}, 7, 5); b.Ball(Mat::Gold, {x, s * 11.f, -2.f}, {1.f, 1.f, 0.7f}, 7, 5); } }
		Curved(b, Mat::Steel, 88.f, 58.f, 0.f, 2.5f, 1.3f, 0.9f, 8);
		for (const float s : {-1.f, 1.f})
		{
			std::vector<Vec3> l; std::vector<float> h;
			for (int i = 0; i <= 10; ++i) { const float u = static_cast<float>(i) / 10.f; l.push_back({90.f + 42.f * u, s * (12.f + 5.f * std::sin(u * kPi * 0.7f)), 0.f}); h.push_back(2.4f * (1.f - 0.95f * u * u)); }
			BladeStrip(b, Mat::Steel, l, h, 0.9f);
			// One barb each, turned inward.
			Rod(b, Mat::Steel, {129.f, s * 16.6f, 0.f}, {118.f, s * 10.f, 0.f}, 1.3f, 0.2f, 6);
		}
		for (const float s : {-1.f, 1.f}) { Rod(b, Mat::Steel, {142.f, 0.f, 0.f}, {130.f, s * 5.f, 0.f}, 1.4f, 0.2f, 6); }
		Tassel(b, 62.f); for (Vec3& v : b.Part(Mat::ClothRed).pos) { v.z *= 0.8f; }
		break;
	case Gear::ReedWhip:
	{
		// Three long canes plaited into one, thinner and wilder toward the end.
		for (int i = 0; i < 10; ++i) { const float x = -14.f + 2.4f * static_cast<float>(i); Rod(b, i % 2 ? Mat::Rope : Mat::Bark, {x, 0.f, 0.f}, {x + 2.5f, 0.f, 0.f}, i % 2 ? 2.f : 1.8f, i % 2 ? 2.f : 1.8f, 9); }
		b.Ball(Mat::Bronze, {-16.f, 0.f, 0.f}, {2.6f, 2.4f, 2.4f}, 10, 7); Rod(b, Mat::Bronze, {9.f, 0.f, 0.f}, {12.f, 0.f, 0.f}, 2.5f, 2.1f, 10);
		const auto Line = [](float u) { return Vec3(11.f + 128.f * u, 7.f * std::sin(u * 7.5f) * u, -9.f * std::sin(u * 5.f) * u); };
		for (int k = 0; k < 3; ++k)
		{
			Vec3 last = Line(0.f);
			for (int i = 1; i <= 34; ++i)
			{
				const float u = static_cast<float>(i) / 34.f, a = u * 26.f + 2.094f * static_cast<float>(k), r = 1.6f * (1.f - 0.65f * u);
				const Vec3 p = Line(u) + Vec3(0.f, std::cos(a) * r, std::sin(a) * r);
				Rod(b, k == 0 ? Mat::StoneMoss : k == 1 ? Mat::Rope : Mat::Bark, last, p, 1.25f * (1.05f - 0.75f * (u - 1.f / 34.f)), 1.25f * (1.05f - 0.75f * u), 6);
				last = p;
			}
			// The three ends part.
			Rod(b, k == 0 ? Mat::StoneMoss : Mat::Rope, last, last + Vec3(15.f, -7.f + 7.f * static_cast<float>(k), 5.f - 6.f * static_cast<float>(k % 2)), 0.4f, 0.1f, 5);
		}
		for (int i = 1; i < 6; ++i) { const Vec3 p = Line(0.16f * static_cast<float>(i)); b.Ball(Mat::Bronze, p, {1.6f, 2.5f - 0.2f * static_cast<float>(i), 2.5f - 0.2f * static_cast<float>(i)}, 8, 6); }
		break;
	}
	case Gear::LedgerBow:
	{
		// Square limbs of red lath with counting beads along them, and the ledger itself hanging under the grip.
		for (const float s : {-1.f, 1.f})
		{
			const auto Limb = [s](float u) { return Vec3(11.f * std::sin(u * kPi * 0.92f) - 20.f * u * u, s * 84.f * u, 0.f); };
			Vec3 last = Limb(0.03f);
			for (int i = 1; i <= 10; ++i)
			{
				const float u = static_cast<float>(i) / 10.f; const Vec3 p = Limb(u);
				b.Tube(i > 9 ? Mat::Bronze : Mat::WoodRed, last, p, 2.7f - 1.5f * (u - 0.1f), 2.7f - 1.5f * u, 4, false, true);
				last = p;
			}
			Rod(b, Mat::Bronze, Limb(1.f), Limb(1.f) + Vec3(7.f, s * 5.f, 0.f), 1.2f, 0.3f, 6);
			for (int i = 0; i < 6; ++i) { const float u = 0.26f + 0.09f * static_cast<float>(i); b.Ball(i % 3 == 2 ? Mat::Gold : Mat::Ivory, Limb(u) + Vec3(3.2f, 0.f, 0.f), {1.8f, 2.9f, 2.9f}, 10, 7); }
			Rod(b, Mat::Bronze, Limb(0.20f) + Vec3(3.2f, 0.f, 0.f), Limb(0.80f) + Vec3(3.2f, 0.f, 0.f), 0.4f, 0.4f, 5);
			Rod(b, Mat::Ivory, Limb(1.f), {-20.f, 0.f, 0.f}, 0.22f, 0.22f, 4);
		}
		Handle(b, Mat::Leather, -3.4f, 3.4f, 2.7f); Plate(b, Mat::Bronze, {3.2f, 0.f, 0.f}, {0.8f, 7.f, 2.f});
		// Folded paper between two boards.
		Rod(b, Mat::Rope, {1.f, -8.f, 0.f}, {2.f, -13.f, -5.f}, 0.4f, 0.4f, 5);
		for (int i = 0; i < 5; ++i) { Plate(b, i == 0 || i == 4 ? Mat::Ink : Mat::Ivory, {2.f, -13.f + 1.2f * static_cast<float>(i), -12.f - 0.6f * static_cast<float>(i)}, {4.2f, 0.45f, 7.f}, {i % 2 ? 5.f : -5.f, 0.f, 0.f}); }
		break;
	}
	case Gear::HerdCrook:
	{
		Rod(b, Mat::Bark, {-92.f, 0.f, 0.f}, {62.f, 0.f, 0.f}, 2.1f, 2.f, 9);
		for (int i = 0; i < 6; ++i) { const float x = -78.f + 27.f * static_cast<float>(i); Rod(b, Mat::Bronze, {x, 0.f, 0.f}, {x + 3.f, 0.f, 0.f}, 2.7f, 2.7f, 10); b.Ball(Mat::DeadBark, {x + 12.f, i % 2 ? 1.4f : -1.4f, 0.8f}, {2.6f, 1.5f, 1.5f}, 7, 5); }
		Rod(b, Mat::Bronze, {-98.f, 0.f, 0.f}, {-88.f, 0.f, 0.f}, 0.5f, 2.6f, 8);
		// The hook: out of the staff, over, and back on itself, with a horn's tip.
		Vec3 last{58.f, 0.f, 0.f};
		for (int i = 0; i <= 18; ++i)
		{
			const float u = static_cast<float>(i) / 18.f, a = (-90.f + 262.f * u) * kDeg, r = 21.f - 6.f * u;
			const Vec3 p{62.f + std::cos(a) * r, 21.f + std::sin(a) * r, 0.f};
			Rod(b, Mat::Bronze, last, p, 2.9f - 1.9f * u, 2.8f - 2.0f * u, 9); b.Ball(Mat::Bronze, p, {2.8f - 2.0f * u, 2.8f - 2.0f * u, 2.8f - 2.0f * u}, 8, 6);
			last = p;
		}
		Rod(b, Mat::Ivory, last, last + Vec3(-7.f, -9.f, 0.f), 1.5f, 0.1f, 7);
		// The bell the leaders follow hangs inside the hook.
		Rod(b, Mat::Leather, {82.f, 20.f, 0.f}, {74.f, 20.f, 0.f}, 0.6f, 0.6f, 5); Rod(b, Mat::Bronze, {75.f, 20.f, 0.f}, {72.f, 20.f, 0.f}, 1.4f, 3.2f, 12); Rod(b, Mat::Bronze, {72.f, 20.f, 0.f}, {62.f, 20.f, 0.f}, 3.2f, 5.6f, 12); Rod(b, Mat::Bronze, {62.f, 20.f, 0.f}, {60.6f, 20.f, 0.f}, 6.2f, 6.2f, 12); b.Ball(Mat::Ink, {59.6f, 20.f, 0.f}, {2.f, 1.6f, 1.6f}, 7, 5);
		break;
	}
	case Gear::BasaltRam:
		// Five sticks of the causeway strapped to a carrying pole, the longest in the middle.
		Rod(b, Mat::WoodDark, {-58.f, 0.f, 0.f}, {20.f, 0.f, 0.f}, 2.7f, 3.f, 10); Rod(b, Mat::Bronze, {-64.f, 0.f, 0.f}, {-55.f, 0.f, 0.f}, 3.6f, 3.4f, 10);
		Handle(b, Mat::Leather, -10.f, 6.f, 3.2f); Handle(b, Mat::Leather, -40.f, -24.f, 3.2f);
		Hex(b, Mat::Basalt, {14.f, 0.f, 0.f}, {104.f, 0.f, 0.f}, 9.f);
		for (int i = 0; i < 6; ++i) { const float a = (30.f + 60.f * static_cast<float>(i)) * kDeg, l = i % 3 == 0 ? 96.f : i % 3 == 1 ? 88.f : 92.f; Hex(b, i % 2 ? Mat::Basalt : Mat::StoneDark, {20.f + 3.f * static_cast<float>(i % 3), std::cos(a) * 13.f, std::sin(a) * 13.f}, {l, std::cos(a) * 13.f, std::sin(a) * 13.f}, 7.4f); }
		for (const float x : {30.f, 76.f}) { b.Tube(Mat::Bronze, {x, 0.f, 0.f}, {x + 5.f, 0.f, 0.f}, 21.6f, 21.6f, 12, false, true); for (int i = 0; i < 6; ++i) { const float a = 60.f * static_cast<float>(i) * kDeg; b.Ball(Mat::Gold, {x + 2.5f, std::cos(a) * 21.8f, std::sin(a) * 21.8f}, {1.6f, 1.6f, 1.6f}, 7, 5); } }
		// The break still glows.
		Hex(b, Mat::Lava, {103.6f, 0.f, 0.f}, {104.4f, 0.f, 0.f}, 4.f);
		break;
	case Gear::HollowPicks:
	{
		// A long bone, bored through, with a flint beak lashed across it.
		Handle(b, Mat::Leather, -12.f, 8.f, 1.5f); Rod(b, Mat::Mask, {8.f, 0.f, 0.f}, {34.f, 0.f, 0.f}, 1.7f, 2.2f, 9); b.Ball(Mat::Mask, {-13.f, 0.f, 0.f}, {2.6f, 2.8f, 2.4f}, 9, 7);
		for (int i = 0; i < 3; ++i) { b.Ball(Mat::Ink, {13.f + 6.f * static_cast<float>(i), 0.f, 1.9f}, {1.3f, 0.9f, 0.5f}, 7, 5); }
		std::vector<Vec3> l; std::vector<float> h;
		for (int i = 0; i <= 12; ++i) { const float u = static_cast<float>(i) / 12.f; l.push_back({36.f - 13.f * u * u, 1.f + 35.f * u, 0.f}); h.push_back(4.6f * (1.f - u) + 0.15f); }
		BladeStrip(b, Mat::Porcelain, l, h, 1.f); for (Vec3& v : l) { v.x += 0.4f; } for (float& v : h) { v *= 0.72f; } BladeStrip(b, Mat::Ink, l, h, 1.6f);
		// A blunt end to knock with.
		b.Tube(Mat::Mask, {36.f, -1.f, 0.f}, {37.f, -13.f, 0.f}, 3.2f, 4.2f, 9, false, true); b.Tube(Mat::Ink, {37.f, -12.6f, 0.f}, {37.05f, -13.4f, 0.f}, 2.4f, 2.4f, 9, false, true);
		for (int i = 0; i < 4; ++i) { Rod(b, Mat::Rope, {31.f + 2.6f * static_cast<float>(i), -3.4f, 2.6f}, {32.f + 2.6f * static_cast<float>(i), 3.4f, 2.6f}, 0.7f, 0.7f, 5); Rod(b, Mat::Rope, {31.f + 2.6f * static_cast<float>(i), -3.4f, -2.6f}, {32.f + 2.6f * static_cast<float>(i), 3.4f, -2.6f}, 0.7f, 0.7f, 5); }
		break;
	}
	default: return false;
	}
	return true;
}

/** The six bodies. Each has one outline that no other guardian has. */
template <class D> void ReedFigures(D&& Def)
{
	{ // The Lock Warden: a tall man in oilskin under a lock gate that he carries on his back, its board drawn up over his hat.
		FigureDef& d = Def(Look::LockWarden, "LockWarden", 1.5f); d.p.shoulderW = 22.f; d.p.thigh = 47.f; d.p.shin = 45.f; d.p.hip = 100.f;
		Wear w; w.skin = Mat::SkinPale; w.top = w.sleeve = Mat::ClothBlue; w.trouser = Mat::Leather; w.boot = Mat::Ink; w.trim = Mat::StoneMoss; w.belt = Mat::Rope; w.hair = Mat::ClothGrey; w.cut = 1; w.robe = w.gloves = true; w.plate = Mat::Leather; w.hem = 74.f; w.flare = 0.86f; w.bulk = 1.16f; Body(d, w);
		d.main = Gear::SluiceFork; d.hands = 2;
		With(d, Joint::Head, [](Builder& b)
		{
			// A sou'wester: short in front, long behind, and a beard the river has been in.
			b.Lathe(Mat::Ink, {-1.f, 0.f, 21.f}, {{16.f, -1.4f}, {15.f, 0.2f}, {10.6f, 2.f}, {9.6f, 7.f}, {6.f, 11.f}, {0.f, 12.4f}}, 18);
			Loft(b, Mat::Ink, {{21.f, 13.f, 13.f, -4.f}, {12.f, 16.f, 15.f, -8.f}, {4.f, 17.f, 15.f, -11.f}}, 14, 0, 0.f, 110.f, 250.f);
			Loft(b, Mat::ClothGrey, {{12.f, 4.f, 6.4f, 5.f}, {4.f, 5.f, 7.f, 7.f}, {-8.f, 3.4f, 5.f, 9.f}, {-17.f, 0.8f, 1.2f, 9.f}}, 12, 5, 0.12f);
		});
		With(d, Joint::Chest, [](Builder& b)
		{
			// The wheel that works the gate sits on his breastbone.
			for (int i = 0; i < 18; ++i) { const float a = 20.f * static_cast<float>(i) * kDeg, c = a + 20.f * kDeg; Rod(b, Mat::Bronze, {19.f, std::cos(a) * 11.f, 21.f + std::sin(a) * 11.f}, {19.f, std::cos(c) * 11.f, 21.f + std::sin(c) * 11.f}, 1.5f, 1.5f, 7); }
			for (int i = 0; i < 6; ++i) { const float a = 60.f * static_cast<float>(i) * kDeg; Rod(b, Mat::Bronze, {17.f, 0.f, 21.f}, {19.f, std::cos(a) * 11.f, 21.f + std::sin(a) * 11.f}, 1.2f, 0.9f, 6); Rod(b, Mat::WoodRed, {19.f, std::cos(a) * 11.f, 21.f + std::sin(a) * 11.f}, {25.f, std::cos(a) * 11.f, 21.f + std::sin(a) * 11.f}, 1.2f, 1.4f, 7); }
			b.Ball(Mat::Gold, {18.f, 0.f, 21.f}, {3.4f, 3.f, 3.f}, 10, 7);
			Loft(b, Mat::Ink, {{41.f, 11.f, 14.f}, {36.f, 16.f, 25.f}, {26.f, 18.f, 28.f}, {23.f, 18.f, 28.f}}, 20, 9, 0.03f);
		});
		With(d, Joint::Back, [](Builder& b)
		{
			// Two posts, a sill, a head beam, and the board hanging between them.
			for (const float s : {-1.f, 1.f})
			{
				Plate(b, Mat::WoodDark, {0.f, s * 30.f, 0.f}, {4.f, 4.f, 66.f}); Plate(b, Mat::Bronze, {0.f, s * 30.f, 64.f}, {5.f, 5.f, 3.f}); Plate(b, Mat::Bronze, {0.f, s * 30.f, -60.f}, {5.f, 5.f, 3.f});
				Rod(b, Mat::Rope, {4.f, s * 21.f, 30.f}, {4.f, s * 21.f, 58.f}, 1.f, 1.f, 6);
				Rod(b, Mat::Leather, {6.f, s * 17.f, -14.f}, {-1.f, s * 28.f, -20.f}, 1.8f, 1.8f, 6);
			}
			Plate(b, Mat::WoodDark, {0.f, 0.f, 59.f}, {5.f, 38.f, 4.5f}); Plate(b, Mat::WoodDark, {0.f, 0.f, -44.f}, {4.f, 32.f, 3.5f});
			Rod(b, Mat::Bronze, {0.f, -36.f, 68.f}, {0.f, 36.f, 68.f}, 2.6f, 2.6f, 10); for (const float s : {-1.f, 1.f}) { b.Tube(Mat::Rope, {0.f, s * 21.f - 5.f, 68.f}, {0.f, s * 21.f + 5.f, 68.f}, 5.f, 5.f, 12, false, true); }
			for (int i = 0; i < 5; ++i) { Plate(b, i % 2 ? Mat::WoodRed : Mat::WoodDark, {1.f, 0.f, 8.f + 8.2f * static_cast<float>(i)}, {2.4f, 26.f, 3.9f}); }
			for (const float s : {-1.f, 1.f}) { Plate(b, Mat::Bronze, {3.6f, s * 17.f, 24.f}, {0.8f, 2.2f, 20.f}); }
			// Weed where the water has stood.
			Rng g(12); for (int i = 0; i < 22; ++i) { const float y = g.R(-27.f, 27.f), z = g.R(2.f, 8.f); Rod(b, Mat::StoneMoss, {1.f, y, z}, {2.f, y + g.R(-2.f, 2.f), z - g.R(8.f, 26.f)}, 1.2f, 0.2f, 5); }
		});
	}
	{ // The Basket Maker: a dome of wickerwork with a woman somewhere in it. Crouched, she is a basket.
		FigureDef& d = Def(Look::BasketMaker, "BasketMaker", 1.24f); d.p.shoulderW = 27.f; d.p.upper = 31.f; d.p.fore = 30.f;
		Wear w; w.skin = Mat::SkinPale; w.top = w.sleeve = Mat::ClothTeal; w.trouser = Mat::ClothGrey; w.trim = Mat::Rope; w.belt = Mat::Rope; w.boot = Mat::Rope; w.cut = 1; w.bulk = 0.86f; w.longSleeve = true; w.face = false; Body(d, w);
		d.main = Gear::ReedWhip;
		With(d, Joint::Head, [](Builder& b)
		{
			b.Ball(Mat::Ink, {0.f, 0.f, 15.f}, {8.4f, 7.2f, 10.f}, 12, 9);
			// The hat is a fish trap turned over, and two lights look out through the canes.
			Wicker(b, {{6.f, 17.5f, 17.5f, 0.f}, {16.f, 17.f, 17.f}, {27.f, 14.5f, 14.5f}, {36.f, 9.5f, 9.5f}, {42.f, 4.f, 4.f}}, 16, 4.f, 1.f);
			b.Ball(Mat::Rope, {0.f, 0.f, 44.f}, {3.f, 3.f, 3.4f}, 9, 7); Rod(b, Mat::Rope, {0.f, 0.f, 46.f}, {-4.f, 2.f, 57.f}, 1.f, 0.3f, 6); Rod(b, Mat::StoneMoss, {0.f, 0.f, 46.f}, {4.f, -3.f, 55.f}, 0.9f, 0.2f, 6);
			for (const float s : {-1.f, 1.f}) { b.Ball(Mat::SpiritGold, {17.f, s * 4.4f, 15.f}, {1.f, 2.1f, 1.f}, 8, 6); }
		});
		With(d, Joint::Chest, [](Builder& b) { Wicker(b, {{42.f, 12.f, 12.f}, {36.f, 20.f, 19.f}, {24.f, 25.f, 24.f}, {8.f, 28.f, 28.f}, {-8.f, 30.f, 32.f}}, 18, 5.2f, 1.3f); });
		With(d, Joint::Pelvis, [](Builder& b)
		{
			Wicker(b, {{12.f, 29.f, 31.f}, {-6.f, 31.f, 34.f}, {-26.f, 31.f, 34.f}, {-44.f, 26.f, 30.f}}, 18, 5.4f, 1.3f);
			// Canes left long at the hem, and the knife she trims them with.
			Rng g(5); for (int i = 0; i < 26; ++i) { const float a = 13.8f * static_cast<float>(i) * kDeg; Rod(b, i % 3 ? Mat::Rope : Mat::StoneMoss, {std::cos(a) * 26.f, std::sin(a) * 30.f, -43.f}, {std::cos(a) * g.R(26.f, 31.f), std::sin(a) * g.R(30.f, 35.f), -43.f - g.R(5.f, 15.f)}, 0.9f, 0.3f, 5); }
		});
		// In her left hand, the lid.
		With(d, Joint::HandL, [](Builder& b) { Builder c; Wicker(c, {{0.f, 19.f, 19.f}, {3.f, 14.f, 14.f}, {6.f, 5.f, 5.f}}, 14, 2.f, 0.8f); for (const MeshPart& m : c.parts) { MeshPart& to = b.Part(m.mat); const uint32_t at = static_cast<uint32_t>(to.pos.size()); for (const Vec3& v : m.pos) { to.pos.push_back({v.x, -v.z - 4.f, v.y - 6.f}); } for (const Vec3& v : m.nrm) { to.nrm.push_back({v.x, -v.z, v.y}); } to.uv.insert(to.uv.end(), m.uv.begin(), m.uv.end()); for (const uint32_t i : m.idx) { to.idx.push_back(i + at); } } });
	}
	{ // The Sand Auditor: a narrow column of cream cloth under an abacus as wide as a door. Two large white hands do the talking.
		FigureDef& d = Def(Look::SandAuditor, "SandAuditor", 1.32f); d.p.neck = 48.f; d.p.thigh = 47.f; d.p.shin = 45.f; d.p.hip = 100.f; d.p.shoulderW = 16.f;
		Wear w; w.skin = Mat::Mask; w.top = w.sleeve = Mat::ClothCream; w.trouser = Mat::ClothCream; w.trim = Mat::Ink; w.belt = Mat::Ink; w.boot = Mat::Leather; w.cut = 1; w.robe = true; w.hem = 92.f; w.flare = 0.60f; w.bulk = 0.80f; w.face = false; Body(d, w);
		d.main = Gear::LedgerBow; d.hands = 2;
		With(d, Joint::Head, [](Builder& b)
		{
			Rod(b, Mat::Ink, {0.f, 0.f, -8.f}, {0.f, 0.f, 8.f}, 5.f, 4.6f, 10);
			b.Ball(Mat::Ink, {-1.f, 0.f, 17.f}, {8.8f, 7.4f, 10.6f}, 12, 9);
			// A veil of ruled paper instead of a face.
			for (int i = 0; i < 7; ++i) { const float y = -7.8f + 2.6f * static_cast<float>(i), x = 10.6f - 0.12f * y * y * 0.5f; Plate(b, Mat::Ivory, {x, y, 11.f}, {0.3f, 1.15f, 15.f}); for (int k = 0; k < 5; ++k) { Plate(b, k == 2 ? Mat::ClothRed : Mat::Ink, {x + 0.4f, y, 1.f + 5.f * static_cast<float>(k)}, {0.12f, 0.9f, 0.3f}); } }
			// The abacus: a frame of dark wood, nine wires and their beads.
			for (const float s : {-1.f, 1.f}) { Plate(b, Mat::WoodDark, {s * 17.f, 0.f, 30.f}, {2.f, 42.f, 2.6f}); Plate(b, Mat::WoodDark, {0.f, s * 41.f, 30.f}, {17.f, 2.f, 2.6f}); }
			Plate(b, Mat::WoodDark, {5.f, 0.f, 30.f}, {1.f, 41.f, 2.2f});
			for (int i = 0; i < 9; ++i) { const float y = -34.f + 8.5f * static_cast<float>(i); Rod(b, Mat::Bronze, {-16.f, y, 30.f}, {16.f, y, 30.f}, 0.5f, 0.5f, 5); for (int k = 0; k < 6; ++k) { const float x = k == 5 ? 9.f + 3.f * static_cast<float>(i % 2) : -14.f + 3.1f * static_cast<float>(k) + (k > (i * 2) % 4 ? 3.2f : 0.f); b.Ball(k == 5 ? Mat::Gold : i % 3 == 1 ? Mat::ClothRed : Mat::Ivory, {x, y, 30.f}, {1.4f, 3.4f, 3.4f}, 9, 6); } }
			b.Ball(Mat::Ink, {0.f, 0.f, 27.f}, {10.f, 9.f, 5.f}, 12, 7);
			for (const float s : {-1.f, 1.f}) { Rod(b, Mat::ClothRed, {14.f, s * 38.f, 28.f}, {14.f, s * 38.f, 6.f}, 0.5f, 0.5f, 5); b.Ball(Mat::Gold, {14.f, s * 38.f, 5.f}, {1.8f, 1.8f, 2.4f}, 8, 6); }
		});
		// Gloves two sizes too large, so that a signal can be read across a dune.
		for (const Joint j : {Joint::HandL, Joint::HandR})
		{
			With(d, j, [j](Builder& b)
			{
				const float s = j == Joint::HandL ? -1.f : 1.f;
				b.Ball(Mat::Porcelain, {-0.6f, 0.f, -6.f}, {3.4f, 6.f, 7.4f}, 12, 9); Band(b, Mat::Ink, 1.f, 5.2f, 5.6f, 1.6f);
				for (int i = 0; i < 4; ++i) { const float y = -4.6f + 3.1f * static_cast<float>(i); Rod(b, Mat::Porcelain, {-1.6f, y, -11.f}, {-6.4f, y * 1.1f, -14.6f}, 1.75f, 1.6f, 7); Rod(b, Mat::Porcelain, {-6.4f, y * 1.1f, -14.6f}, {-9.4f, y * 1.1f, -10.4f}, 1.6f, 1.3f, 7); }
				Rod(b, Mat::Porcelain, {-1.6f, -s * 5.4f, -5.f}, {-8.f, -s * 5.4f, -9.4f}, 1.9f, 1.5f, 7);
			});
		}
		With(d, Joint::Pelvis, [](Builder& b)
		{
			// A ledger unfolds down his front, longer than he is.
			std::vector<Vec3> l; for (int i = 0; i <= 12; ++i) { l.push_back({17.f + 2.f * static_cast<float>(i % 2) + 0.35f * static_cast<float>(i), 0.f, 12.f - 7.4f * static_cast<float>(i)}); } b.Cloth(Mat::Ivory, l, {0.f, 1.f, 0.f}, 17.f);
			for (int i = 1; i < 12; ++i) { Plate(b, i % 4 ? Mat::Ink : Mat::ClothRed, {18.8f + 0.35f * static_cast<float>(i), 0.f, 8.6f - 7.4f * static_cast<float>(i)}, {0.4f, 6.4f - 1.5f * static_cast<float>(i % 3), 0.5f}); }
		});
		With(d, Joint::Back, [](Builder& b) { for (int i = 0; i < 3; ++i) { const float y = -7.f + 7.f * static_cast<float>(i); Rod(b, i == 1 ? Mat::ClothRed : Mat::Ink, {10.f, y, -34.f}, {8.f, y * 1.3f, 14.f}, 3.f, 3.2f, 10); Rod(b, Mat::Bronze, {8.f, y * 1.3f, 13.f}, {8.f, y * 1.3f, 16.f}, 3.6f, 3.6f, 10); for (int k = 0; k < 3; ++k) { Rod(b, Mat::Ivory, {8.f + 1.2f * static_cast<float>(k - 1), y * 1.3f, 14.f}, {8.f + 2.f * static_cast<float>(k - 1), y * 1.4f + static_cast<float>(k), 25.f}, 0.8f, 0.8f, 5); } } });
	}
	{ // The Copper Herdsman: horns wider than his shoulders over a bell of copper scales.
		FigureDef& d = Def(Look::CopperHerdsman, "CopperHerdsman", 1.46f); d.p.shoulderW = 24.f;
		Wear w; w.skin = Mat::Leather; w.top = w.sleeve = Mat::ClothRed; w.trouser = Mat::Leather; w.trim = Mat::Bronze; w.belt = Mat::Leather; w.boot = Mat::Fur; w.cut = 1; w.gloves = true; w.plate = Mat::Leather; w.face = false; w.bulk = 1.3f; Body(d, w);
		d.main = Gear::HerdCrook; d.hands = 2;
		With(d, Joint::Head, [](Builder& b)
		{
			// The mask of the lead bull.
			Loft(b, Mat::Bronze, {{-4.f, 4.f, 5.f, 15.f}, {1.f, 6.6f, 6.6f, 12.f}, {9.f, 9.f, 8.4f, 6.f}, {19.f, 11.f, 10.f, 1.f}, {27.f, 8.f, 8.f, -1.f}, {30.f, 1.f, 1.f, -1.f}}, 16);
			for (const float s : {-1.f, 1.f})
			{
				b.Ball(Mat::Lava, {10.6f, s * 6.2f, 15.f}, {1.4f, 1.8f, 1.1f}, 8, 6); b.Ball(Mat::Ink, {18.6f, s * 2.6f, -1.f}, {1.f, 1.5f, 1.1f}, 8, 6);
				Vec3 last{0.f, s * 8.f, 23.f}; float r = 4.6f;
				for (int i = 1; i <= 12; ++i) { const float u = static_cast<float>(i) / 12.f; const Vec3 p{16.f * u * u, s * (8.f + 46.f * std::sin(u * kPi * 0.5f)), 23.f - 9.f * std::sin(u * kPi) + 32.f * u * u * u}; const float n = 4.6f * (1.f - u) + 0.3f; Rod(b, i > 9 ? Mat::Ink : Mat::Ivory, last, p, r, n, 10); if (i == 2 || i == 7) { b.Ball(Mat::Bronze, p, {n + 1.1f, n + 1.1f, n + 1.1f}, 9, 7); } last = p; r = n; }
				Rod(b, Mat::Leather, {-1.f, s * 9.f, 14.f}, {-5.f, s * 17.f, 8.f}, 3.2f, 0.8f, 7);
			}
			for (int i = 0; i < 12; ++i) { const float a = 30.f * static_cast<float>(i) * kDeg, c = a + 30.f * kDeg; Rod(b, Mat::Gold, {19.6f, std::cos(a) * 3.6f, -5.4f + std::sin(a) * 3.6f}, {19.6f, std::cos(c) * 3.6f, -5.4f + std::sin(c) * 3.6f}, 0.8f, 0.8f, 6); }
		});
		With(d, Joint::Chest, [](Builder& b)
		{
			// Rows of copper leaves, each over the one below.
			Loft(b, Mat::Leather, {{42.f, 11.f, 14.f}, {34.f, 20.f, 27.f}, {16.f, 26.f, 34.f}, {-14.f, 33.f, 41.f}}, 22, 0, 0.f, 20.f, 340.f);
			for (int row = 0; row < 6; ++row)
			{
				const float u = static_cast<float>(row) / 5.f, z = 36.f - 47.f * u, rx = Lerp(19.f, 33.5f, std::sqrt(u)), ry = Lerp(26.f, 41.5f, std::sqrt(u)); const int n = 16 + row * 2;
				for (int i = 0; i < n; ++i) { const float a = (24.f + 312.f * (static_cast<float>(i) + (row % 2 ? 0.5f : 0.f)) / static_cast<float>(n)); const Vec3 o{std::cos(a * kDeg), std::sin(a * kDeg), 0.f}; Plate(b, (i + row) % 5 == 0 ? Mat::Gold : Mat::Bronze, {o.x * rx, o.y * ry, z}, {0.8f, 4.8f, 6.4f}, {-16.f, a, 0.f}); }
			}
			for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Fur, {-2.f, s * 17.f, 39.f}, {12.f, 11.f, 6.f}, 12, 8); }
		});
		With(d, Joint::Pelvis, [](Builder& b) { for (int i = 0; i < 3; ++i) { const float y = -15.f + 15.f * static_cast<float>(i); Rod(b, Mat::Leather, {17.f, y, 8.f}, {19.f, y, -4.f}, 0.8f, 0.8f, 5); b.Lathe(Mat::Bronze, {19.f, y, -19.f}, {{6.6f, 0.f}, {6.f, 1.f}, {5.f, 9.f}, {3.f, 14.f}, {0.2f, 15.f}}, 12); b.Ball(Mat::Ink, {19.f, y, -19.f}, {1.7f, 1.7f, 2.4f}, 7, 5); } });
		for (const Joint j : {Joint::ShinL, Joint::ShinR}) { With(d, j, [](Builder& b) { Rng g(6); for (int i = 0; i < 16; ++i) { const float a = 22.5f * static_cast<float>(i) * kDeg; Rod(b, Mat::Fur, {std::cos(a) * 7.f, std::sin(a) * 7.f, -14.f}, {std::cos(a) * 9.6f, std::sin(a) * 9.6f, -30.f - g.R(0.f, 6.f)}, 2.4f, 0.6f, 6); } }); }
	}
	{ // The Pillar Bearer: a hill of six-sided stone on two legs, bent under it, with a small lit face low in front.
		FigureDef& d = Def(Look::PillarBearer, "PillarBearer", 2.35f); d.p.shoulderW = 29.f; d.p.lean = 5.f; d.p.hipW = 12.f;
		Wear w; w.skin = w.top = w.sleeve = Mat::Basalt; w.trouser = w.boot = Mat::Basalt; w.trim = Mat::Bronze; w.belt = Mat::Bronze; w.cut = 1; w.face = false; w.bulk = 1.55f; w.gloves = true; w.plate = Mat::StoneDark; Body(d, w);
		d.main = Gear::BasaltRam; d.hands = 2;
		With(d, Joint::Head, [](Builder& b)
		{
			// The head sits forward of the load.
			Plate(b, Mat::StoneDark, {9.f, 0.f, 4.f}, {9.f, 8.f, 9.f}, {-10.f, 0.f, 0.f}); Plate(b, Mat::Basalt, {12.f, 0.f, 11.f}, {9.f, 10.f, 3.f}, {-14.f, 0.f, 0.f}); Plate(b, Mat::Basalt, {15.f, 0.f, -4.f}, {5.f, 6.5f, 3.f}, {-6.f, 0.f, 0.f});
			for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Lava, {18.4f, s * 4.2f, 4.4f}, {1.2f, 1.9f, 1.1f}, 8, 6); }
		});
		With(d, Joint::Chest, [](Builder& b)
		{
			// Bronze yoke, and the glow of what keeps him standing between the stones.
			b.Ball(Mat::Lava, {13.f, 0.f, 15.f}, {6.f, 8.f, 9.f}, 12, 8); for (int i = 0; i < 4; ++i) { const float a = (-54.f + 36.f * static_cast<float>(i)) * kDeg; Hex(b, Mat::Basalt, {17.f, std::sin(a) * 13.f, 2.f + 3.f * static_cast<float>(i % 2)}, {18.f, std::sin(a) * 13.f, 29.f + 4.f * static_cast<float>(i % 2)}, 5.4f); }
			Rod(b, Mat::Bronze, {2.f, -36.f, 38.f}, {2.f, 36.f, 38.f}, 4.6f, 4.6f, 10); for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Bronze, {2.f, s * 36.f, 38.f}, {6.4f, 5.f, 6.4f}, 12, 8); }
		});
		With(d, Joint::Back, [](Builder& b)
		{
			// The causeway he stands under. The tallest sticks are in the middle of his back.
			for (int r = 0; r < 4; ++r)
			{
				for (int c = -3; c <= 3; ++c)
				{
					const float y = 13.f * static_cast<float>(c) + (r % 2 ? 6.5f : 0.f), x = 14.f - 11.2f * static_cast<float>(r), jag = static_cast<float>((c * 7 + r * 11 + 33) % 5);
					const float top = 44.f - 0.022f * y * y - 5.f * std::fabs(static_cast<float>(r) - 1.4f) + 5.f * jag, foot = -30.f - 4.f * jag + 0.012f * y * y;
					Hex(b, (c + r * 2 + 8) % 3 ? Mat::Basalt : Mat::StoneDark, {x, y, foot}, {x - 4.f, y * 1.08f, top}, 7.3f);
					if ((c + r + 8) % 4 == 0) { b.Ball(Mat::StoneMoss, {x - 4.f, y * 1.08f, top}, {6.4f, 6.4f, 1.6f}, 8, 5); }
				}
			}
		});
		for (const Joint j : {Joint::ForeL, Joint::ForeR}) { With(d, j, [](Builder& b) { for (int i = 0; i < 6; ++i) { const float a = (60.f * static_cast<float>(i) + 15.f) * kDeg; Hex(b, i % 2 ? Mat::Basalt : Mat::StoneDark, {std::cos(a) * 7.f, std::sin(a) * 7.f, 2.f + static_cast<float>(i % 3)}, {std::cos(a) * 6.4f, std::sin(a) * 6.4f, -20.f - 2.f * static_cast<float>(i % 3)}, 3.8f); } Band(b, Mat::Bronze, -14.f, 11.4f, 11.4f, 1.8f); }); }
		for (const Joint j : {Joint::ShinL, Joint::ShinR}) { With(d, j, [](Builder& b) { for (int i = 0; i < 6; ++i) { const float a = (60.f * static_cast<float>(i) + 15.f) * kDeg; Hex(b, i % 2 ? Mat::Basalt : Mat::StoneDark, {std::cos(a) * 8.f, std::sin(a) * 8.f, 4.f - static_cast<float>(i % 3)}, {std::cos(a) * 9.f, std::sin(a) * 9.f, -36.f}, 4.6f); } }); }
		// The rest of the pillar, on the end of what he strikes with.
		With(d, Joint::Grip, [](Builder& b)
		{
			for (int i = 0; i < 10; ++i) { const float a = 36.f * static_cast<float>(i) * kDeg; Hex(b, i % 2 ? Mat::Basalt : Mat::StoneDark, {24.f + 2.f * static_cast<float>(i % 3), std::cos(a) * 21.f, std::sin(a) * 21.f}, {110.f - 3.f * static_cast<float>(i % 4), std::cos(a) * 21.f, std::sin(a) * 21.f}, 6.8f); }
			for (const float x : {40.f, 90.f}) { b.Tube(Mat::Bronze, {x, 0.f, 0.f}, {x + 6.f, 0.f, 0.f}, 28.4f, 28.4f, 14, false, true); }
		});
	}
	{ // The Cave Listener: no eyes, two ears like open doors, and arms that reach its ankles.
		FigureDef& d = Def(Look::CaveListener, "CaveListener", 1.88f); d.p.upper = 37.f; d.p.fore = 37.f; d.p.shoulderW = 20.f; d.p.lean = 8.f; d.p.thigh = 43.f; d.p.shin = 44.f;
		Wear w; w.skin = Mat::SkinPale; w.top = w.sleeve = Mat::SkinPale; w.trouser = Mat::ClothGrey; w.trim = Mat::Rope; w.belt = Mat::Rope; w.boot = Mat::SkinPale; w.cut = 1; w.longSleeve = false; w.face = false; w.bulk = 0.86f; Body(d, w);
		d.main = d.off = Gear::HollowPicks; d.hands = 3;
		With(d, Joint::Head, [](Builder& b)
		{
			// Skin over where eyes would be, a nose folded like a leaf, and a small open mouth.
			Loft(b, Mat::SkinPale, {{0.f, 4.f, 4.6f, 11.f}, {5.f, 7.f, 6.4f, 9.f}, {12.f, 11.f, 8.f, 4.f}, {20.f, 11.f, 8.6f, 0.f}, {27.f, 7.f, 6.f, -2.f}, {30.f, 1.f, 1.f, -3.f}}, 16);
			b.Ball(Mat::Ink, {16.6f, 0.f, 4.f}, {2.f, 3.2f, 2.4f}, 10, 7);
			for (const float s : {-1.f, 1.f}) { b.Tri(Mat::Leather, {16.f, 0.f, 9.f}, {19.f, s * 3.6f, 13.f}, {13.f, s * 1.f, 21.f}, {1.f, s * 0.4f, 0.2f}); b.Tri(Mat::Leather, {16.f, 0.f, 9.f}, {19.f, s * 3.6f, 13.f}, {13.f, s * 1.f, 21.f}, {-1.f, s * -0.4f, -0.2f}); Rod(b, Mat::Mask, {16.4f, s * 1.8f, 5.8f}, {16.8f, s * 1.8f, 2.8f}, 0.5f, 0.1f, 5); }
			for (const float s : {-1.f, 1.f})
			{
				// The ear is a dish: a thin shell, darker inside, with ribs that run to its tip.
				const Vec3 root{-1.f, s * 6.f, 17.f}, tip{-9.f, s * 39.f, 58.f}; const Vec3 way = Norm(tip - root); const Vec3 out = Norm(Cross(way, Vec3(1.f, 0.f, 0.f)) * s), front = Norm(Cross(out, way) * s);
				const auto Rim = [&](float a) { const float u = 0.5f - 0.5f * std::cos(a * kDeg), w1 = 17.f * std::sin(std::pow(u, 0.7f) * kPi); return root + (tip - root) * u + out * (a <= 180.f ? w1 : 0.f) - out * (a > 180.f ? w1 : 0.f) + front * (5.f * std::sin(u * kPi)); };
				for (int i = 0; i < 24; ++i) { const float a = 15.f * static_cast<float>(i); const Vec3 p = Rim(a), q = Rim(a + 15.f), c = Mix(root, tip, 0.42f) - front * 6.f; b.Tri(Mat::RobeRed, p, q, c, front); b.Tri(Mat::SkinPale, p - front * 1.4f, q - front * 1.4f, c - front * 2.4f, -front); Rod(b, Mat::SkinPale, p, q, 1.1f, 1.1f, 6); }
				for (int i = 0; i < 4; ++i) { const Vec3 to = Rim(40.f + 35.f * static_cast<float>(i)); Rod(b, Mat::SkinPale, root + front * 1.f, Mix(root, to, 0.9f) + front * 1.f, 0.9f, 0.3f, 5); }
			}
		});
		With(d, Joint::Chest, [](Builder& b)
		{
			// Ribs, a spine, and a string of the stones it has listened to.
			for (int i = 0; i < 6; ++i) { const float z = 3.f + 5.2f * static_cast<float>(i); const std::vector<Ring> t = Torso(0.86f); Wrap(b, Mat::Mask, z, Across(t, z, true) + 0.6f, Across(t, z, false) + 0.6f, 0.9f, 8, -1.6f, 25.f, 155.f); Wrap(b, Mat::Mask, z, Across(t, z, true) + 0.6f, Across(t, z, false) + 0.6f, 0.9f, 8, -1.6f, 205.f, 335.f); }
			for (int i = 0; i < 9; ++i) { b.Ball(Mat::Mask, {-12.f - 1.6f * std::sin(static_cast<float>(i) * 0.4f), 0.f, -4.f + 5.6f * static_cast<float>(i)}, {2.6f, 2.f, 2.2f}, 8, 6); Rod(b, Mat::Mask, {-13.f, 0.f, -4.f + 5.6f * static_cast<float>(i)}, {-20.f, 0.f, -1.f + 5.6f * static_cast<float>(i)}, 1.4f, 0.2f, 6); }
			for (int i = 0; i < 9; ++i) { const float a = (-64.f + 16.f * static_cast<float>(i)) * kDeg; b.Ball(i % 2 ? Mat::Basalt : Mat::StoneDark, {std::cos(a) * 14.f, std::sin(a) * 15.f, 31.f - 7.f * std::cos(a)}, {2.6f, 2.8f, 2.8f}, 8, 6); }
		});
		With(d, Joint::Pelvis, [](Builder& b) { for (int i = 0; i < 14; ++i) { const float a = 25.7f * static_cast<float>(i); const Vec3 o{std::cos(a * kDeg), std::sin(a * kDeg), 0.f}; b.Cloth(i % 3 ? Mat::ClothGrey : Mat::Leather, {o * 13.f + Vec3(0.f, 0.f, 8.f), o * 16.f + Vec3(0.f, 0.f, -8.f), o * 17.5f + Vec3(0.f, 0.f, -26.f - 5.f * static_cast<float>(i % 3))}, YawRight(a), 7.f); } });
	}
	{ // One head of the copper herd: plates over nothing, still walking.
		constexpr float big = 1.16f;     // four-legged figures have no scale of their own, so the size goes into the mesh
		FigureDef& d = Def(Look::CopperBull, "CopperBull", 1.f);
		Animal(d, Mat::Bronze, 70.f * big, 24.f * big, 73.f * big, 17.f * big, 19.f * big, 7.f * big, Mat::Lava, 30.f * big);
		const auto Horned = [&d](Joint j, auto&& make) { With(d, j, [&](Builder& b) { Builder c; make(c); for (const MeshPart& m : c.parts) { MeshPart& to = b.Part(m.mat); const uint32_t at = static_cast<uint32_t>(to.pos.size()); for (const Vec3& v : m.pos) { to.pos.push_back(v * big); } to.nrm.insert(to.nrm.end(), m.nrm.begin(), m.nrm.end()); to.uv.insert(to.uv.end(), m.uv.begin(), m.uv.end()); for (const uint32_t i : m.idx) { to.idx.push_back(i + at); } } }); };
		Horned(Joint::Chest, [](Builder& b) { b.Ball(Mat::Bronze, {-8.f, 0.f, 24.f}, {24.f, 17.f, 15.f}, 14, 10); for (int i = 0; i < 5; ++i) { Rod(b, Mat::Leather, {-22.f + 8.f * static_cast<float>(i), 0.f, 34.f}, {-25.f + 8.f * static_cast<float>(i), 0.f, 45.f}, 2.2f, 0.4f, 6); } b.Lathe(Mat::Gold, {17.f, 0.f, -24.f}, {{6.f, 0.f}, {5.4f, 1.f}, {4.4f, 8.f}, {2.4f, 12.f}, {0.2f, 12.6f}}, 12); });
		Horned(Joint::Pelvis, [](Builder& b) { for (int i = 0; i < 4; ++i) { const float x = 4.f + 15.f * static_cast<float>(i); std::vector<Vec3> l; for (int k = 0; k <= 12; ++k) { const float a = (-70.f + 26.7f * static_cast<float>(k)) * kDeg; l.push_back({x, std::cos(a) * 23.f, 4.f + std::sin(a) * 26.5f}); } for (size_t k = 1; k < l.size(); ++k) { Rod(b, i % 2 ? Mat::Gold : Mat::Leather, l[k - 1], l[k], 1.5f, 1.5f, 6); } } });
		Horned(Joint::Head, [](Builder& b) { for (const float s : {-1.f, 1.f}) { Vec3 last{-2.f, s * 6.f, 8.f}; float r = 3.4f; for (int i = 1; i <= 8; ++i) { const float u = static_cast<float>(i) / 8.f; const Vec3 p{-2.f + 14.f * u * u, s * (6.f + 25.f * std::sin(u * kPi * 0.5f)), 8.f - 3.f * std::sin(u * kPi) + 21.f * u * u * u}; const float n = 3.4f * (1.f - u) + 0.25f; Rod(b, i > 6 ? Mat::Ink : Mat::Ivory, last, p, r, n, 9); last = p; r = n; } } Wrap(b, Mat::Gold, 0.f, 3.f, 3.f, 0.7f, 12, 0.f); for (Vec3& v : b.Part(Mat::Gold).pos) { v = {v.z + 24.f, v.y, v.x - 7.f}; } });
	}
}
