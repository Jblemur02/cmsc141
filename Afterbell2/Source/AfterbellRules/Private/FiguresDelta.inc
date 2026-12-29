// Bodies and arms of the Orchard, the Mirror Coast and Stillwater. Included by FigureParts.cpp, whose shapes it uses.
// Every outline is meant to be told from any other at thirty paces: a tree in a skirt, a stack of candles, a lamp on legs,
// a lopsided reef, a shelf that walks, and a pair of scales with a belly.

/** A bough that forks as it goes, with something growing at its ends. */
void DeltaBranch(Builder& b, Rng& g, Mat m, const Vec3& from, const Vec3& dir, float len, float rad, int depth, const std::function<void(const Vec3&, const Vec3&)>& tip)
{
	const Vec3 bow{g.R(-0.28f, 0.28f), g.R(-0.28f, 0.28f), g.R(-0.05f, 0.30f)};
	const Vec3 mid = from + dir * (len * 0.55f), d = Norm(dir + bow), end = mid + d * (len * 0.45f);
	Rod(b, m, from, mid, rad, rad * 0.82f, 7); Rod(b, m, mid, end, rad * 0.82f, depth ? rad * 0.62f : rad * 0.25f, 7);
	if (depth <= 0) { if (tip) { tip(end, d); } return; }
	for (const float s : {-1.f, 1.f})
	{
		const Vec3 side = Norm(Cross(d, Vec3(0.3f, g.R(-0.4f, 0.4f), 1.f)), {0.f, 1.f, 0.f}) * s;
		DeltaBranch(b, g, m, s > 0.f ? end : mid + d * (len * 0.2f), Norm(d + side * g.R(0.5f, 0.85f) + Vec3(0.f, 0.f, 0.12f)), len * g.R(0.58f, 0.76f), rad * 0.62f, depth - 1, tip);
	}
}
/** A candle that has burned for a while. */
void DeltaCandle(Builder& b, const Vec3& foot, float h, float r)
{
	b.Lathe(Mat::Ivory, foot, {{r * 1.5f, 0.f}, {r * 1.25f, h * 0.10f}, {r, h * 0.22f}, {r * 0.96f, h * 0.9f}, {r * 1.06f, h * 0.96f}, {r * 0.8f, h}, {0.01f, h * 0.95f}}, 10);
	for (int i = 0; i < 3; ++i) { const float a = (40.f + 125.f * static_cast<float>(i)) * kDeg; Rod(b, Mat::Ivory, foot + Vec3(std::cos(a) * r, std::sin(a) * r, h * 0.94f), foot + Vec3(std::cos(a) * r * 1.12f, std::sin(a) * r * 1.12f, h * (0.35f + 0.15f * static_cast<float>(i))), r * 0.2f, r * 0.34f, 5); }
	b.Ball(Mat::Flame, foot + Vec3(0.f, 0.f, h + r * 1.5f), {r * 0.5f, r * 0.5f, r * 1.5f}, 7, 6);
}
/** An open book lying in the hand: X is up the page, its face along Z. */
void DeltaBook(Builder& b, float len, float wide, Mat cover)
{
	for (const float s : {-1.f, 1.f})
	{
		Plate(b, cover, {len * 0.5f, s * wide * 0.5f, -1.6f}, {len * 0.54f, wide * 0.53f, 0.5f}, {0.f, 0.f, s * -7.f});
		for (int i = 0; i < 4; ++i) { Plate(b, i % 2 ? Mat::PaperDim : Mat::Ivory, {len * 0.5f, s * (wide * 0.49f - 0.3f * static_cast<float>(i)), -0.4f + 0.9f * static_cast<float>(i)}, {len * 0.49f, wide * 0.47f, 0.4f}, {0.f, 0.f, s * (-6.f - 2.f * static_cast<float>(i))}); }
		for (int i = 0; i < 7; ++i) { Plate(b, Mat::Ink, {len * (0.12f + 0.12f * static_cast<float>(i)), s * wide * 0.47f, 4.1f}, {0.28f, wide * (i % 3 == 2 ? 0.22f : 0.36f), 0.1f}, {0.f, 0.f, s * -13.f}); }
	}
	Rod(b, cover, {-1.f, 0.f, -2.4f}, {len + 1.f, 0.f, -2.4f}, 1.4f, 1.4f, 8);
	b.Cloth(Mat::ClothRed, {{len * 0.1f, 0.f, 2.f}, {-3.f, 0.6f, 1.f}, {-9.f, 1.4f, -5.f}, {-12.f, 1.f, -14.f}}, {0.f, 1.f, 0.f}, 2.4f);
}
/** One pan of a pair of scales, hanging from `top` along `down`. */
void DeltaPan(Builder& b, const Vec3& top, const Vec3& down, float drop, float r, Mat m)
{
	const Vec3 at = top + down * drop, side = Norm(Cross(down, Vec3(0.f, 1.f, 0.2f)), {1.f, 0.f, 0.f}), other = Cross(down, side);
	for (int i = 0; i < 3; ++i) { const float a = 120.f * static_cast<float>(i) * kDeg; Rod(b, Mat::Bronze, top, at + (side * std::cos(a) + other * std::sin(a)) * r, 0.45f, 0.45f, 5); }
	std::vector<Vec3> grid; const int n = 20;
	const float out[4] = {1.f, 0.86f, 0.55f, 0.02f}, deep[4] = {0.f, 0.22f, 0.36f, 0.42f};
	for (int q = 0; q < 4; ++q) { for (int i = 0; i <= n; ++i) { const float a = 360.f * static_cast<float>(i % n) / n * kDeg; grid.push_back(at + (side * std::cos(a) + other * std::sin(a)) * (r * out[q]) + down * (r * deep[q])); } }
	b.Smoothed(m, grid, n + 1, 4, at - down * r); b.Smoothed(m, grid, n + 1, 4, at - down * r, true);
	Vec3 last; for (int i = 0; i <= n; ++i) { const float a = 360.f * static_cast<float>(i) / n * kDeg; const Vec3 p = at + (side * std::cos(a) + other * std::sin(a)) * r; if (i) { b.Tube(Mat::Gold, last, p, r * 0.05f, r * 0.05f, 5, false, false); } last = p; }
}

/** The arms of the six. True when it was one of them. */
bool DeltaGear(Gear g, Builder& b)
{
	switch (g)
	{
	case Gear::PruningHook:
	{
		// A billhook: straight back, belly and beak in front, and a shoot that was never cut off.
		Handle(b, Mat::Leather, -17.f, 13.f, 1.7f); b.Ball(Mat::Bronze, {-18.f, 0.f, 0.f}, {2.2f, 2.4f, 2.4f}, 10, 7); Rod(b, Mat::Bronze, {12.f, 0.f, 0.f}, {17.f, 0.f, 0.f}, 2.6f, 2.1f, 10);
		std::vector<Vec3> l; std::vector<float> h;
		for (int i = 0; i <= 18; ++i)
		{
			const float u = static_cast<float>(i) / 18.f;
			if (u < 0.6f) { const float k = u / 0.6f; l.push_back({16.f + 44.f * k, -2.6f * k, 0.f}); h.push_back(2.6f + 1.8f * k); }
			else { const float a = (u - 0.6f) / 0.4f * 172.f * kDeg; l.push_back({60.f + std::sin(a) * 19.f, 12.4f - std::cos(a) * 15.f, 0.f}); h.push_back(std::max(0.12f, 4.4f * (1.f - std::pow((u - 0.6f) / 0.4f, 1.6f)))); }
		}
		BladeStrip(b, Mat::Steel, l, h, 0.8f);
		for (float& v : h) { v *= 0.36f; } BladeStrip(b, Mat::Leaf, l, h, 1.05f);
		Vec3 last{-6.f, 0.f, 2.f};
		for (int i = 1; i <= 16; ++i) { const float a = 2.1f * static_cast<float>(i) * 0.5f; const Vec3 p{-6.f + 2.5f * static_cast<float>(i), std::cos(a) * 2.7f, std::sin(a) * 2.7f}; Rod(b, Mat::Weeds, last, p, 0.55f, 0.55f, 5); if (i % 3 == 0) { Rod(b, Mat::DeadBark, p, p + Vec3(1.6f, (p.y > 0.f ? 1.f : -1.f) * 3.f, p.z), 0.5f, 0.05f, 5); } last = p; }
		for (int i = 0; i < 4; ++i) { const float a = 1.7f * static_cast<float>(i); b.Ball(Mat::Leaf, {30.f + 3.f * static_cast<float>(i), std::cos(a) * 3.6f - 3.f, std::sin(a) * 3.f}, {3.f, 1.6f, 0.5f}, 7, 5); }
		return true;
	}
	case Gear::SealBlade:
	{
		// A clerk's sword: a square edge, no point, and the stamp where the pommel should be.
		Handle(b, Mat::Ink, -11.f, 8.f, 1.6f);
		Plate(b, Mat::Bronze, {-14.f, 0.f, 0.f}, {3.f, 4.6f, 4.6f}); Plate(b, Mat::LanternRed, {-17.4f, 0.f, 0.f}, {0.7f, 3.8f, 3.8f});
		for (int i = 0; i < 3; ++i) { Plate(b, Mat::Bronze, {-18.2f, 0.f, -2.4f + 2.4f * static_cast<float>(i)}, {0.5f, i == 1 ? 1.4f : 3.f, 0.5f}); } Plate(b, Mat::Bronze, {-18.2f, 0.f, 0.f}, {0.5f, 0.6f, 3.f});
		Plate(b, Mat::Bronze, {9.f, 0.f, 0.f}, {1.6f, 8.6f, 2.6f}); for (const float s : {-1.f, 1.f}) { Plate(b, Mat::Bronze, {11.6f, s * 8.f, 0.f}, {2.f, 1.2f, 2.2f}); }
		{ std::vector<Vec3> l; std::vector<float> h; for (int i = 0; i <= 12; ++i) { const float u = static_cast<float>(i) / 12.f; l.push_back({10.f + 76.f * u, 0.f, 0.f}); h.push_back(3.1f + 1.7f * u); } BladeStrip(b, Mat::Steel, l, h, 0.9f); for (float& v : h) { v *= 0.30f; } BladeStrip(b, Mat::Gold, l, h, 1.12f); }
		Plate(b, Mat::Steel, {87.6f, 0.f, 0.f}, {2.2f, 5.6f, 1.3f});
		// Wax has run down the flat from the last time it was used.
		for (int i = 0; i < 7; ++i) { const float x = 26.f + 8.6f * static_cast<float>(i), s = i % 2 ? 1.f : -1.f; b.Ball(Mat::LanternRed, {x, 0.8f * s, 0.95f}, {5.4f - 0.4f * static_cast<float>(i % 3), 1.5f, 0.5f}, 8, 5); b.Ball(Mat::LanternRed, {x + 5.f, 1.6f * s, 1.f}, {1.3f, 1.2f, 0.7f}, 7, 5); }
		b.Cloth(Mat::ClothRed, {{8.f, -8.f, 0.f}, {2.f, -10.f, -6.f}, {-1.f, -10.6f, -16.f}, {-1.f, -9.6f, -27.f}}, {0.3f, 0.f, 1.f}, 3.4f); b.Cloth(Mat::ClothRed, {{8.f, -8.f, 1.f}, {5.f, -11.f, -4.f}, {5.f, -12.4f, -12.f}, {6.f, -12.f, -20.f}}, {0.6f, 0.f, 1.f}, 3.f);
		return true;
	}
	case Gear::SunLance:
	{
		// The lens sits where other spears have a tassel. Rays hold it, and the point is a pin of glass.
		Shaft(b, Mat::WoodDark, -92.f, 66.f, 1.9f); Rod(b, Mat::Gold, {-104.f, 0.f, 0.f}, {-92.f, 0.f, 0.f}, 0.4f, 2.7f, 10); b.Ball(Mat::Gold, {-92.f, 0.f, 0.f}, {3.f, 3.f, 3.f}, 10, 7);
		Rod(b, Mat::Gold, {64.f, 0.f, 0.f}, {73.f, 0.f, 0.f}, 3.f, 2.f, 10);
		constexpr float mid = 86.f, r = 11.f;
		Vec3 last; for (int i = 0; i <= 26; ++i) { const float a = 360.f * static_cast<float>(i) / 26.f * kDeg; const Vec3 p{mid + std::cos(a) * r, std::sin(a) * r, 0.f}; if (i) { b.Tube(Mat::Gold, last, p, 1.25f, 1.25f, 7, false, false); b.Ball(Mat::Gold, p, {1.25f, 1.25f, 1.25f}, 7, 5); } last = p; }
		b.Ball(Mat::Ice, {mid, 0.f, 0.f}, {r - 1.f, r - 1.f, 2.9f}, 18, 10); b.Ball(Mat::SpiritGold, {mid, 0.f, 0.f}, {3.f, 3.f, 3.2f}, 10, 8);
		for (int i = 0; i < 12; ++i) { const float a = (30.f * static_cast<float>(i) + 15.f) * kDeg; if (std::cos(a) < -0.9f) { continue; } const Vec3 d{std::cos(a), std::sin(a), 0.f}; Rod(b, Mat::Gold, Vec3(mid, 0.f, 0.f) + d * (r + 0.6f), Vec3(mid, 0.f, 0.f) + d * (r + (i % 2 ? 9.f : 6.f)), 1.3f, 0.15f, 6); }
		Curved(b, Mat::Steel, mid + r, 52.f, 0.f, 2.8f, 0.7f, 1.4f, 10); Curved(b, Mat::SpiritGold, mid + r + 3.f, 40.f, 0.f, 0.8f, 0.3f, 1.6f, 6);
		b.Cloth(Mat::ClothCream, {{58.f, 0.f, 0.f}, {55.f, 1.f, -12.f}, {52.f, 0.f, -26.f}, {50.f, 2.f, -38.f}}, {1.f, 0.f, 0.2f}, 6.f);
		return true;
	}
	case Gear::CoralBuckler:
	{
		// Bronze grown over by a reef. The branches point outward: it is worn to be hit with.
		b.Lathe(Mat::Bronze, {0.f, 0.f, 0.f}, {{0.01f, 9.5f}, {9.f, 8.6f}, {19.f, 4.4f}, {26.f, 0.4f}, {25.f, -1.4f}, {12.f, 2.4f}, {0.01f, 4.f}}, 24); Wrap(b, Mat::Gold, 0.f, 26.f, 26.f, 1.3f, 26, 0.f);
		b.Ball(Mat::Porcelain, {0.f, 0.f, 10.4f}, {4.6f, 4.6f, 4.2f}, 14, 10); Wrap(b, Mat::WoodRed, 9.2f, 5.4f, 5.4f, 1.3f, 14, 0.f);
		Rng g2(41);
		for (int i = 0; i < 7; ++i)
		{
			const float a = (360.f / 7.f * static_cast<float>(i) + g2.R(-8.f, 8.f)) * kDeg; const Vec3 d{std::cos(a), std::sin(a), 0.f};
			DeltaBranch(b, g2, i % 3 == 2 ? Mat::Ivory : Mat::WoodRed, d * 8.f + Vec3(0.f, 0.f, 8.f), Norm(d + Vec3(0.f, 0.f, 0.05f)), g2.R(15.f, 20.f), 1.9f, 2, [&b, i](const Vec3& p, const Vec3&) { b.Ball(i % 3 == 2 ? Mat::Ivory : Mat::WoodRed, p, {1.1f, 1.1f, 1.1f}, 6, 4); });
		}
		for (int i = 0; i < 16; ++i) { const float a = g2.R(0.f, 360.f) * kDeg, q = g2.R(11.f, 24.f), z = 8.f - q * 0.28f; b.Lathe(i % 4 ? Mat::StoneMoss : Mat::Ivory, {std::cos(a) * q, std::sin(a) * q, z}, {{1.9f, 0.f}, {1.3f, 1.7f}, {0.6f, 1.8f}, {0.4f, 0.8f}}, 7); }
		return true;
	}
	case Gear::QuillSaber:
	{
		// Half a feather, half a sabre. The point is slit like a nib and still wet.
		Handle(b, Mat::Leather, -13.f, 6.f, 1.4f); b.Lathe(Mat::Gold, {0.f, 0.f, 0.f}, {{0.02f, 0.f}, {0.03f, 0.01f}}, 6);
		b.Ball(Mat::Porcelain, {8.f, 0.f, 0.f}, {3.f, 3.6f, 3.6f}, 12, 9); Rod(b, Mat::Gold, {10.4f, 0.f, 0.f}, {12.f, 0.f, 0.f}, 3.2f, 2.4f, 12); { Vec3 last{6.f, 3.f, 0.f}; for (int i = 1; i <= 9; ++i) { const float a = static_cast<float>(i) / 9.f * kPi; const Vec3 p{6.f - 9.5f * (1.f - std::cos(a)), 3.f + 5.4f * std::sin(a), 0.f}; Rod(b, Mat::Gold, last, p, 0.7f, 0.7f, 6); last = p; } }
		const float len = 86.f, bend = 15.f;
		const auto On = [&](float u) { return Vec3(11.f + len * u, -bend * u * u, 0.f); };
		Curved(b, Mat::Steel, 11.f, len, bend, 1.7f, 1.4f, 0.5f, 16);
		for (const float s : {-1.f, 1.f}) { Rod(b, Mat::Ink, On(0.90f) + Vec3(0.f, 0.1f, s * 0.5f), On(0.99f) + Vec3(0.f, 0.1f, s * 0.2f), 0.24f, 0.1f, 5); } b.Ball(Mat::Ink, On(0.90f), {1.1f, 0.8f, 0.8f}, 8, 6);
		// The vane stands on the back of the blade, barb by barb, with the gaps an old feather has.
		for (int i = 0; i < 34; ++i)
		{
			if (i == 11 || i == 12 || i == 23) { continue; }
			const float u = 0.06f + 0.0205f * static_cast<float>(i), wide = 9.5f * std::sin(std::min(1.f, u * 1.35f + 0.12f) * kPi * 0.92f) + 2.f;
			const Vec3 a = On(u) + Vec3(0.f, -1.2f, 0.f), c = On(u + 0.02f) + Vec3(0.f, -1.2f, 0.f), d{-0.55f, -0.84f, 0.f};
			for (const float s : {-1.f, 1.f}) { b.Quad(i % 7 == 3 ? Mat::PaperDim : Mat::Ivory, a, c, c + d * wide * 0.96f, a + d * wide, {0.f, 0.f, s}); }
		}
		Rod(b, Mat::PaperDim, On(0.02f) + Vec3(0.f, -1.f, 0.f), On(0.76f) + Vec3(0.f, -1.f, 0.f), 0.7f, 0.4f, 6);
		return true;
	}
	case Gear::BalanceScales:
	{
		// Held by the post. The pans hang toward the hand, so it stands upright when nobody is being weighed.
		Handle(b, Mat::Leather, -15.f, 10.f, 1.7f); b.Ball(Mat::Bronze, {-17.f, 0.f, 0.f}, {3.f, 3.4f, 3.4f}, 10, 8); Rod(b, Mat::Bronze, {10.f, 0.f, 0.f}, {66.f, 0.f, 0.f}, 1.9f, 1.4f, 10);
		for (const float x : {12.f, 34.f, 56.f}) { Rod(b, Mat::Gold, {x, 0.f, 0.f}, {x + 2.4f, 0.f, 0.f}, 2.7f, 2.7f, 12); }
		std::vector<Vec3> l; std::vector<float> h; for (int i = 0; i <= 14; ++i) { const float u = -1.f + static_cast<float>(i) / 7.f; l.push_back({64.f - 5.f * u * u + 3.f * std::cos(u * 7.f), 31.f * u, 0.f}); h.push_back(2.3f - 1.2f * std::fabs(u)); }
		BladeStrip(b, Mat::Bronze, l, h, 1.5f);
		b.Ball(Mat::Gold, {66.f, 0.f, 0.f}, {3.6f, 3.6f, 3.f}, 12, 9); Curved(b, Mat::Steel, 68.f, 19.f, 0.f, 2.2f, 0.7f, 0.9f, 6);
		for (const float s : {-1.f, 1.f}) { DeltaPan(b, {58.f, s * 30.f, 0.f}, {-1.f, 0.f, 0.f}, 22.f, 11.f, Mat::Bronze); }
		for (int i = 0; i < 5; ++i) { const float a = 1.3f * static_cast<float>(i); b.Tube(Mat::Gold, {34.2f + 0.7f * static_cast<float>(i), 30.f + std::cos(a) * 3.f, std::sin(a) * 3.f}, {35.4f + 0.7f * static_cast<float>(i), 30.f + std::cos(a) * 3.f, std::sin(a) * 3.f}, 3.2f, 3.2f, 10, false, true); }
		return true;
	}
	case Gear::ReefPike:
		// Three tines, one of them broken, and a reef on the shaft.
		Rod(b, Mat::WoodDark, {-70.f, 0.f, 0.f}, {66.f, 0.f, 0.f}, 2.4f, 2.1f, 9); Rod(b, Mat::Bronze, {60.f, 0.f, 0.f}, {72.f, 0.f, 0.f}, 3.6f, 3.f, 10); Rod(b, Mat::Bronze, {70.f, -13.f, 0.f}, {70.f, 13.f, 0.f}, 2.2f, 2.2f, 8);
		Curved(b, Mat::Bronze, 70.f, 48.f, 0.f, 2.6f, 0.9f, 1.4f, 8); for (const float s : {-1.f, 1.f}) { Rod(b, Mat::Bronze, {70.f, s * 13.f, 0.f}, {s > 0.f ? 106.f : 88.f, s * 14.f, 0.f}, 2.f, s > 0.f ? 0.2f : 1.7f, 7); }
		{ Rng g3(7); for (int i = 0; i < 5; ++i) { const float a = 2.2f * static_cast<float>(i); DeltaBranch(b, g3, i % 2 ? Mat::Ivory : Mat::WoodRed, {22.f + 9.f * static_cast<float>(i), 0.f, 0.f}, Norm(Vec3(0.4f, std::cos(a), std::sin(a))), 10.f, 1.3f, 1, nullptr); } }
		return true;
	case Gear::Ledger: DeltaBook(b, 34.f, 24.f, Mat::ClothBlue); return true;
	default: return false;
	}
}

template <class Def> void DeltaFigures(const Def& def)
{
	{ // Graftmother: an old tree that learned to walk. A skirt of roots, a crown of strange blossom, and every arm tied on.
		FigureDef& d = def(Look::Graftmother, "Graftmother", 2.05f); d.p.shoulderW = 26.f; d.p.shoulderZ = 34.f; d.p.upper = 32.f; d.p.fore = 33.f;
		Wear w; w.skin = w.top = w.sleeve = w.trouser = w.boot = Mat::Bark; w.trim = Mat::ClothCream; w.belt = Mat::Rope; w.cut = 1; w.face = false; w.longSleeve = false; w.bulk = 1.22f; Body(d, w); d.main = Gear::PruningHook;
		With(d, Joint::Pelvis, [](Builder& b)
		{
			Rng g(12);
			// The skirt: roots that leave the waist and reach the ground all round her.
			for (int i = 0; i < 19; ++i)
			{
				const float a = (360.f / 19.f * static_cast<float>(i) + g.R(-6.f, 6.f)) * kDeg, wide = g.R(38.f, 47.f); const Vec3 o{std::cos(a), std::sin(a), 0.f}, t{-o.y, o.x, 0.f};
				if (o.x > 0.80f && std::fabs(o.y) < 0.36f) { continue; }
				const Vec3 p[5] = {o * 15.f + Vec3(0.f, 0.f, 13.f), o * 25.f + Vec3(0.f, 0.f, -8.f) + t * g.R(-4.f, 4.f), o * (wide * 0.82f) + Vec3(0.f, 0.f, -42.f) + t * g.R(-6.f, 6.f), o * wide + Vec3(0.f, 0.f, -72.f) + t * g.R(-7.f, 7.f), o * (wide + g.R(3.f, 9.f)) + Vec3(0.f, 0.f, -90.f)};
				const float r = g.R(4.2f, 6.f); for (int q = 0; q < 4; ++q) { Rod(b, i % 4 == 1 ? Mat::DeadBark : Mat::Bark, p[q], p[q + 1], r * (1.f - 0.17f * static_cast<float>(q)), r * (0.83f - 0.19f * static_cast<float>(q)), 7); b.Ball(i % 4 == 1 ? Mat::DeadBark : Mat::Bark, p[q + 1], Vec3(1.f, 1.f, 1.f) * (r * (0.82f - 0.18f * static_cast<float>(q))), 7, 5); }
			}
			// The apron, and the pocket with the names in it.
			b.Cloth(Mat::ClothCream, {{17.f, 0.f, 10.f}, {25.f, 0.f, -14.f}, {31.f, 0.f, -42.f}, {33.f, 0.f, -70.f}}, {0.f, 1.f, 0.f}, 30.f);
			for (int i = 0; i < 5; ++i) { Plate(b, Mat::PaperDim, {25.f + 0.8f * static_cast<float>(i), -9.f + 4.4f * static_cast<float>(i), -12.f - 2.f * static_cast<float>(i % 2)}, {0.3f, 1.9f, 6.f}, {-14.f, 0.f, g.R(-14.f, 14.f)}); }
		});
		With(d, Joint::Chest, [](Builder& b)
		{
			b.Ball(Mat::Bark, {-9.f, 0.f, 27.f}, {17.f, 24.f, 17.f}, 14, 10);
			// Where the light of the roots arrives.
			b.Ball(Mat::SpiritGold, {15.4f, 0.f, 20.f}, {4.4f, 6.4f, 7.4f}, 12, 9); for (int i = 0; i < 8; ++i) { const float a = 45.f * static_cast<float>(i) * kDeg; Rod(b, Mat::DeadBark, {17.f, std::cos(a) * 8.f, 20.f + std::sin(a) * 9.f}, {13.f, std::cos(a + 0.5f) * 15.f, 20.f + std::sin(a + 0.5f) * 15.f}, 2.2f, 1.f, 6); }
			for (int i = 0; i < 4; ++i) { const float z = 2.f + 4.f * static_cast<float>(i); Band(b, Mat::ClothCream, z, 17.2f, 20.4f, 1.5f); }
			Rng g(5); for (int i = 0; i < 14; ++i) { const float a = g.R(80.f, 280.f) * kDeg, z = g.R(22.f, 42.f); b.Ball(Mat::Leaf, {-9.f + std::cos(a) * 17.f, std::sin(a) * 23.f, z}, {5.f, 6.f, 3.4f}, 7, 5); }
		});
		With(d, Joint::Head, [](Builder& b)
		{
			// A long face of peeled wood under a crown that is six different trees.
			Loft(b, Mat::Ivory, {{-1.f, 2.4f, 2.8f, 11.f}, {5.f, 5.f, 4.8f, 8.f}, {13.f, 8.f, 7.f, 4.f}, {21.f, 8.8f, 8.f, 1.6f}, {28.f, 6.f, 6.4f}}, 14); Loft(b, Mat::Bark, {{4.f, 9.f, 9.f, -4.f}, {14.f, 10.6f, 10.4f, -3.f}, {24.f, 10.4f, 10.4f, -2.f}, {33.f, 7.f, 7.f, -2.f}}, 14, 7, 0.08f, 62.f, 298.f);
			for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Ink, {9.6f, s * 3.6f, 17.6f}, {1.8f, 2.4f, 1.3f}, 9, 6); b.Ball(Mat::SpiritGold, {10.9f, s * 3.6f, 17.6f}, {0.7f, 0.9f, 0.7f}, 7, 5); Rod(b, Mat::Bark, {10.4f, s * 1.2f, 21.4f}, {8.4f, s * 6.8f, 20.4f}, 1.1f, 0.7f, 6); }
			Rod(b, Mat::Ink, {11.f, -2.6f, 7.6f}, {11.f, 2.6f, 7.6f}, 0.5f, 0.5f, 5);
			Rng g(33); const Mat bloom[6] = {Mat::ClothCream, Mat::Maple, Mat::Leaf, Mat::Ivory, Mat::ClothRed, Mat::Gold};
			for (int i = 0; i < 6; ++i)
			{
				const float a = (60.f * static_cast<float>(i) + 24.f) * kDeg; const Vec3 dir = Norm(Vec3(std::cos(a) * 0.9f, std::sin(a) * 1.25f, 0.9f));
				DeltaBranch(b, g, i % 2 ? Mat::Bark : Mat::DeadBark, Vec3(-2.f + std::cos(a) * 3.f, std::sin(a) * 4.f, 28.f), dir, 30.f, 3.4f, 2, [&b, &g, &bloom, i](const Vec3& p, const Vec3&) { for (int q = 0; q < 3; ++q) { b.Ball(bloom[i], p + Vec3(g.R(-4.f, 4.f), g.R(-4.f, 4.f), g.R(-2.f, 3.f)), {g.R(3.f, 5.f), g.R(3.f, 5.f), g.R(2.f, 3.4f)}, 7, 5); } });
				// Each graft is tied, and each has its name on it.
				const Vec3 tie = Vec3(-2.f + std::cos(a) * 3.f, std::sin(a) * 4.f, 28.f) + dir * 7.f; b.Ball(Mat::ClothCream, tie, {4.2f, 4.2f, 3.f}, 9, 6); Rod(b, Mat::Rope, tie, tie + Vec3(0.f, 0.f, -9.f), 0.3f, 0.3f, 4); Plate(b, Mat::PaperDim, tie + Vec3(0.f, 0.f, -13.f), {0.4f, 2.f, 4.4f}, {0.f, a / kDeg, 0.f});
			}
		});
		for (const bool left : {true, false})
		{
			With(d, left ? Joint::ArmL : Joint::ArmR, [](Builder& b) { for (int i = 0; i < 3; ++i) { Band(b, Mat::ClothCream, -7.f - 3.2f * static_cast<float>(i), 8.8f, 8.6f, 1.3f); } Rng g(8); DeltaBranch(b, g, Mat::DeadBark, {-4.f, 0.f, -2.f}, Norm(Vec3(-0.8f, 0.1f, 0.7f)), 17.f, 2.f, 1, [&b](const Vec3& p, const Vec3&) { b.Ball(Mat::Leaf, p, {4.f, 4.f, 2.6f}, 7, 5); }); });
			With(d, left ? Joint::ForeL : Joint::ForeR, [](Builder& b) { for (int i = 0; i < 2; ++i) { Band(b, Mat::ClothCream, -4.f - 3.f * static_cast<float>(i), 7.f, 7.f, 1.2f); } for (int i = 0; i < 6; ++i) { const float a = 1.9f * static_cast<float>(i); Rod(b, Mat::DeadBark, {std::cos(a) * 4.f, std::sin(a) * 4.f, -9.f - 3.6f * static_cast<float>(i)}, {std::cos(a) * 10.f, std::sin(a) * 10.f, -7.f - 3.6f * static_cast<float>(i)}, 1.2f, 0.1f, 6); } });
		}
		With(d, Joint::HandL, [](Builder& b) { for (int i = 0; i < 5; ++i) { const float a = (-50.f + 25.f * static_cast<float>(i)) * kDeg; const Vec3 k{-3.f, std::sin(a) * 7.f, -11.f}, e{-1.f, std::sin(a) * 13.f, -24.f - 5.f * std::cos(a)}; Rod(b, Mat::DeadBark, {0.f, std::sin(a) * 3.f, -5.f}, k, 1.9f, 1.5f, 6); Rod(b, Mat::DeadBark, k, e, 1.5f, 0.2f, 6); } });
	}
	{ // The Wax Notary: a tall black hat with candles on its brim, a stole of wax, and the great seal on his chest.
		FigureDef& d = def(Look::WaxNotary, "WaxNotary", 1.30f); Wear w; w.skin = Mat::Ivory; w.top = w.sleeve = Mat::Ink; w.trouser = Mat::Ink; w.trim = Mat::RobeRed; w.belt = Mat::RobeRed; w.cut = 1; w.face = false; w.robe = w.gloves = true; w.plate = Mat::Ivory; w.hem = 88.f; w.flare = 0.80f; w.bulk = 0.92f; Body(d, w); d.main = Gear::SealBlade;
		With(d, Joint::Head, [](Builder& b)
		{
			// A face that has been warm once too often.
			Loft(b, Mat::Ivory, {{-9.f, 1.2f, 1.4f, 8.6f}, {-3.f, 2.4f, 2.6f, 8.f}, {4.f, 4.8f, 4.6f, 5.4f}, {12.f, 8.f, 7.2f, 2.4f}, {21.f, 9.2f, 8.2f, 0.6f}, {27.f, 8.6f, 7.8f}}, 16);
			for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Ink, {8.4f, s * 3.6f, 17.f}, {1.6f, 2.2f, 2.f}, 9, 6); Rod(b, Mat::Ivory, {8.2f, s * 4.6f, 14.6f}, {6.f, s * 5.6f, 1.f}, 0.9f, 1.5f, 6); Rod(b, Mat::Ivory, {5.f, s * 6.8f, 12.f}, {4.f, s * 7.2f, -5.f}, 0.8f, 1.4f, 6); b.Ball(Mat::Ivory, {4.f, s * 7.2f, -6.f}, {1.5f, 1.5f, 2.2f}, 7, 5); }
			b.Lathe(Mat::Ink, {0.f, 0.f, 24.f}, {{20.f, 0.f}, {20.4f, 1.4f}, {10.4f, 2.6f}, {9.8f, 6.f}, {11.4f, 26.f}, {13.f, 42.f}, {13.2f, 43.4f}, {0.01f, 43.6f}}, 22); Band(b, Mat::RobeRed, 29.f, 10.8f, 10.8f, 2.2f); b.Lathe(Mat::Ink, {0.f, 0.f, 23.6f}, {{20.f, 0.2f}, {8.f, -0.4f}}, 22);
			for (int i = 0; i < 9; ++i) { const float a = (40.f * static_cast<float>(i) + 20.f) * kDeg; DeltaCandle(b, {std::cos(a) * 16.4f, std::sin(a) * 16.4f, 25.2f}, 7.f + 3.4f * static_cast<float>((i * 5) % 4), 1.7f); }
		});
		With(d, Joint::Chest, [](Builder& b)
		{
			// The seal of the house. His stance is written round it in light.
			b.Tube(Mat::RobeRed, {12.f, 0.f, 17.f}, {17.f, 0.f, 17.f}, 11.4f, 10.4f, 22, false, true); { Rng g(3); for (int i = 0; i < 11; ++i) { const float a = 33.f * static_cast<float>(i) * kDeg; b.Ball(Mat::RobeRed, {14.6f, std::cos(a) * 11.4f, 17.f + std::sin(a) * 11.4f}, {2.4f, g.R(2.f, 3.4f), g.R(2.f, 3.4f)}, 7, 5); } }
			for (const float s : {-1.f, 1.f}) { b.Tube(Mat::Gold, {17.f, s * 4.6f, 11.f}, {17.f, s * 4.6f, 23.f}, 0.8f, 0.8f, 6, false, true); } b.Tube(Mat::Gold, {17.f, -4.6f, 17.f}, {17.f, 4.6f, 17.f}, 0.8f, 0.8f, 6, false, true); b.Tube(Mat::Gold, {17.f, 0.f, 9.f}, {17.f, 0.f, 25.f}, 0.8f, 0.8f, 6, false, true);
			for (const float s : {-1.f, 1.f})
			{
				b.Cloth(Mat::RobeRed, {{-6.f, s * 9.f, 41.f}, {7.f, s * 11.5f, 38.f}, {13.6f, s * 11.f, 26.f}, {14.6f, s * 10.4f, 4.f}, {17.f, s * 11.f, -26.f}, {19.f, s * 12.f, -52.f}}, {0.f, 1.f, 0.f}, 8.f);
				for (int i = 0; i < 3; ++i) { DeltaCandle(b, {-5.f + 5.f * static_cast<float>(i), s * (16.f + 1.6f * static_cast<float>(i % 2)), 36.5f - 1.6f * static_cast<float>(i % 2)}, 8.f + 5.f * static_cast<float>((i * 2 + 1) % 3), 2.2f); }
				b.Ball(Mat::Ivory, {-1.f, s * 16.6f, 35.6f}, {9.f, 5.4f, 3.f}, 10, 7); for (int i = 0; i < 4; ++i) { Rod(b, Mat::Ivory, {-6.f + 4.f * static_cast<float>(i), s * 20.f, 35.f}, {-6.f + 4.f * static_cast<float>(i), s * 22.4f, 24.f - 5.f * static_cast<float>(i % 3)}, 1.5f, 0.9f, 6); }
			}
		});
		Extra(d, Joint::Pelvis, [](Builder& b) { for (int i = 0; i < 5; ++i) { const float y = -16.f + 8.f * static_cast<float>(i); Rod(b, i % 2 ? Mat::PaperDim : Mat::Ivory, {-17.f, y - 9.f, 4.f + 3.f * static_cast<float>(i % 2)}, {-19.f, y + 9.f, 0.f}, 2.8f, 2.8f, 9); } for (const float s : {-1.f, 1.f}) { b.Cloth(Mat::PaperDim, {{15.f, s * 15.f, 4.f}, {20.f, s * 17.f, -14.f}, {23.f, s * 19.f, -40.f}}, {0.2f, 1.f, 0.f}, 7.f); b.Ball(Mat::LanternRed, {22.4f, s * 18.4f, -34.f}, {1.4f, 3.f, 3.f}, 9, 6); } });
	}
	{ // The Lensmaker: a lamp with legs. A glass eye as wide as his shoulders, a coat to the knee and three brass poles on his back.
		FigureDef& d = def(Look::Lensmaker, "Lensmaker", 1.34f); d.p.thigh = 48.f; d.p.shin = 47.f; d.p.hip = 103.f; Wear w; w.skin = Mat::Leather; w.top = w.sleeve = Mat::ClothCream; w.trouser = Mat::Leather; w.trim = Mat::Gold; w.belt = Mat::Leather; w.boot = Mat::Ink; w.cut = 1; w.face = false; w.gloves = true; w.plate = Mat::Leather; w.bulk = 0.84f; w.robe = true; w.longSleeve = false; w.hem = 52.f; w.flare = 0.88f; Body(d, w); d.main = Gear::SunLance; d.hands = 2;
		With(d, Joint::Head, [](Builder& b)
		{
			const auto Along = [&b](Mat m, const std::vector<Vec2>& p, int sides) { Builder c; c.Lathe(m, {}, p, sides); MeshPart& to = b.Part(m); for (const MeshPart& q : c.parts) { const uint32_t at = static_cast<uint32_t>(to.pos.size()); for (const Vec3& v : q.pos) { to.pos.push_back({v.z, v.x, v.y + 17.f}); } for (const Vec3& v : q.nrm) { to.nrm.push_back({v.z, v.x, v.y}); } to.uv.insert(to.uv.end(), q.uv.begin(), q.uv.end()); for (const uint32_t i : q.idx) { to.idx.push_back(i + at); } } };
			// The housing, the glass and the little wick behind it.
			Along(Mat::Bronze, {{0.01f, -15.f}, {8.f, -13.f}, {12.f, -4.f}, {17.f, 7.f}, {21.f, 11.f}, {21.6f, 14.f}, {19.6f, 14.f}}, 26); Along(Mat::Gold, {{21.4f, 9.f}, {23.4f, 11.f}, {23.4f, 14.6f}, {20.f, 15.4f}}, 26);
			b.Ball(Mat::Ice, {11.6f, 0.f, 17.f}, {6.4f, 19.8f, 19.8f}, 22, 14); b.Ball(Mat::SpiritGold, {15.f, 0.f, 17.f}, {4.f, 6.f, 6.f}, 14, 10);
			for (int i = 0; i < 8; ++i) { const float a = 45.f * static_cast<float>(i) * kDeg; b.Ball(Mat::Gold, {15.4f, std::cos(a) * 21.8f, 17.f + std::sin(a) * 21.8f}, {1.5f, 1.5f, 1.5f}, 7, 5); }
			// A visor against his own light, and a chimney.
			{ std::vector<Vec3> g; for (int r = 0; r < 2; ++r) { for (int i = 0; i <= 10; ++i) { const float a = (30.f + 12.f * static_cast<float>(i)) * kDeg; g.push_back({15.f + 15.f * static_cast<float>(r), std::cos(a) * (23.4f + 2.f * static_cast<float>(r)), 17.f + std::sin(a) * (23.4f + 2.f * static_cast<float>(r))}); } } b.Smoothed(Mat::Leather, g, 11, 2, {20.f, 0.f, 0.f}); b.Smoothed(Mat::Leather, g, 11, 2, {20.f, 0.f, 0.f}, true); }
			b.Lathe(Mat::Bronze, {-6.f, 0.f, 26.f}, {{4.6f, 0.f}, {4.f, 11.f}, {6.f, 12.f}, {6.f, 14.f}, {2.f, 17.f}, {0.01f, 17.4f}}, 12);
		});
		With(d, Joint::Chest, [](Builder& b) { for (const float s : {-1.f, 1.f}) { Loft(b, Mat::Leather, {{40.f, 6.f, 4.f, 0.f, s * 12.f}, {37.f, 9.f, 8.f, 0.f, s * 16.f}, {31.f, 10.f, 7.f, 0.f, s * 19.f}}, 12); b.Cloth(Mat::Leather, {{9.f, s * 9.f, 38.f}, {12.4f, s * 6.f, 22.f}, {12.6f, s * 2.f, 4.f}}, {0.f, 1.f, 0.f}, 3.f); }
			// Spare glasses in a bandolier.
			for (int i = 0; i < 5; ++i) { const float u = static_cast<float>(i) / 4.f, y = -10.f + 20.f * u, z = 32.f - 24.f * u; b.Tube(Mat::Gold, {11.6f, y, z}, {14.4f, y, z}, 3.4f, 3.4f, 12, false, true); b.Ball(i % 2 ? Mat::Ice : Mat::Mirror, {14.2f, y, z}, {1.2f, 2.7f, 2.7f}, 10, 6); } });
		Extra(d, Joint::Back, [](Builder& b) { // The tripod he hangs his work on. Folded, it stands over his shoulders like the hands of a clock.
			for (int i = 0; i < 3; ++i) { const float a = (-34.f + 34.f * static_cast<float>(i)) * kDeg; const Vec3 up{-0.25f, std::sin(a), std::cos(a)}; const Vec3 foot = Vec3(8.f, 0.f, -28.f) + up * -22.f, top = Vec3(8.f, 0.f, -28.f) + up * (i == 1 ? 96.f : 82.f); Rod(b, Mat::WoodDark, foot, top, 2.1f, 1.8f, 8); Rod(b, Mat::Gold, top, top + up * 9.f, 2.f, 0.2f, 7); for (const float k : {0.35f, 0.7f}) { b.Ball(Mat::Gold, Mix(foot, top, k), {2.9f, 2.9f, 2.9f}, 8, 6); } }
			b.Ball(Mat::Leather, {6.f, 0.f, -30.f}, {10.f, 15.f, 13.f}, 12, 8); });
		With(d, Joint::Pelvis, [](Builder& b) { for (int i = 0; i < 4; ++i) { const float y = -15.f + 10.f * static_cast<float>(i); Rod(b, Mat::Gold, {13.f, y, 6.f}, {15.f, y, -8.f}, 1.f, 0.8f, 6); } b.Ball(Mat::Leather, {-2.f, 19.f, -2.f}, {8.f, 5.f, 8.f}, 10, 8); });
	}
	{ // Reef Knight: a drowned suit of armour that the reef has finished. One shoulder is a forest, the helm is a shell.
		FigureDef& d = def(Look::ReefKnight, "ReefKnight", 1.46f); d.p.shoulderW = 25.f; Wear w; w.top = w.sleeve = Mat::StoneDark; w.trouser = Mat::ArmorDark; w.plate = Mat::Bronze; w.plateTrim = Mat::StoneMoss; w.plates = w.gloves = true; w.trim = Mat::ClothTeal; w.belt = Mat::Rope; w.cut = 1; w.face = false; w.bulk = 1.34f; Body(d, w); d.main = Gear::ReefPike; d.off = Gear::CoralBuckler;
		With(d, Joint::Head, [](Builder& b)
		{
			// A whelk, point backwards, with a slit to look out of.
			for (int i = 0; i < 7; ++i) { const float u = static_cast<float>(i) / 6.f, r = 14.5f * (1.f - 0.86f * u); b.Ball(i % 2 ? Mat::Ivory : Mat::Porcelain, {2.f - 30.f * u, 0.f, 16.f + 17.f * u}, {r * 0.8f, r, r}, 16, 10); const float a0 = 20.f; for (int q = 0; q < 5 && i < 5; ++q) { const float a = (a0 + 35.f * static_cast<float>(q)) * kDeg; const Vec3 o{2.f - 30.f * u, std::cos(a) * r, 16.f + 17.f * u + std::sin(a) * r}; Rod(b, Mat::Ivory, o, o + Vec3(-3.f, std::cos(a) * (6.f - static_cast<float>(i)), std::sin(a) * (6.f - static_cast<float>(i))), 1.9f, 0.2f, 6); } }
			Loft(b, Mat::Bronze, {{2.f, 9.f, 9.4f, 3.f}, {10.f, 11.4f, 11.f, 2.6f}, {13.f, 11.8f, 11.4f, 2.6f}}, 16, 0, 0.f, -100.f, 100.f); Plate(b, Mat::Ink, {13.4f, 0.f, 16.4f}, {1.f, 8.f, 2.f}); for (const float s : {-1.f, 1.f}) { b.Ball(Mat::SpiritCyan, {14.f, s * 4.2f, 16.4f}, {0.8f, 1.7f, 1.f}, 8, 5); }
		});
		With(d, Joint::Chest, [](Builder& b)
		{
			Loft(b, Mat::Bronze, {{-6.f, 17.f, 20.f}, {8.f, 18.6f, 24.f}, {26.f, 18.6f, 26.f}, {37.f, 12.f, 18.f}}, 18); Rng g(19);
			for (int i = 0; i < 22; ++i) { const float a = g.R(-95.f, 95.f) * kDeg, z = g.R(-2.f, 30.f); b.Lathe(i % 3 ? Mat::StoneMoss : Mat::Ivory, {std::cos(a) * 18.4f, std::sin(a) * 24.f, z}, {{2.4f, -1.f}, {1.8f, 2.4f}, {0.8f, 2.6f}, {0.6f, 1.f}}, 7); }
			// The right shoulder: a forest that has never seen a gardener.
			b.Ball(Mat::WoodRed, {-2.f, 27.f, 38.f}, {14.f, 14.f, 10.f}, 14, 9);
			for (int i = 0; i < 8; ++i) { const float a = (45.f * static_cast<float>(i) + 10.f) * kDeg; DeltaBranch(b, g, i % 3 == 1 ? Mat::Ivory : Mat::WoodRed, {-2.f + std::cos(a) * 7.f, 28.f + std::sin(a) * 7.f, 43.f}, Norm(Vec3(std::cos(a) * 0.7f - 0.2f, std::sin(a) * 0.6f + 0.35f, 1.f)), g.R(17.f, 25.f), 3.f, 2, [&b, i](const Vec3& p, const Vec3&) { b.Ball(i % 3 == 1 ? Mat::Ivory : Mat::WoodRed, p, {1.5f, 1.5f, 1.5f}, 6, 4); }); }
			// The left: a plain plate and weed.
			Loft(b, Mat::Bronze, {{42.f, 6.f, 4.f, 0.f, -15.f}, {38.f, 12.f, 9.f, 0.f, -21.f}, {30.f, 13.f, 9.f, 0.f, -25.f}}, 14); for (int i = 0; i < 6; ++i) { const float x = -9.f + 3.6f * static_cast<float>(i); b.Cloth(Mat::Weeds, {{x, -28.f, 31.f}, {x + 1.f, -31.f, 18.f}, {x - 1.f, -31.f, 4.f - 4.f * static_cast<float>(i % 3)}}, {1.f, 0.f, 0.f}, 2.6f); }
		});
		With(d, Joint::Pelvis, [](Builder& b) { for (int i = 0; i < 13; ++i) { const float a = (30.f + 25.f * static_cast<float>(i)) * kDeg; const Vec3 o{std::cos(a), std::sin(a), 0.f}; b.Cloth(i % 2 ? Mat::Weeds : Mat::ClothTeal, {o * 19.f + Vec3(0.f, 0.f, 6.f), o * 24.f + Vec3(0.f, 0.f, -16.f), o * 27.f + Vec3(0.f, 0.f, -36.f - 7.f * static_cast<float>(i % 3))}, Vec3(-o.y, o.x, 0.f), 9.f); } });
		// The foot with the ring in it. The chain itself is drawn from the anchor.
		With(d, Joint::ShinL, [](Builder& b) { b.Tube(Mat::Gold, {0.f, 0.f, -38.f}, {0.f, 0.f, -31.f}, 11.5f, 11.f, 14, false, true); Vec3 last; for (int i = 0; i <= 12; ++i) { const float a = 30.f * static_cast<float>(i) * kDeg; const Vec3 p{-15.f + std::cos(a) * 5.f, 0.f, -35.f + std::sin(a) * 5.f}; if (i) { Rod(b, Mat::Gold, last, p, 1.4f, 1.4f, 6); } last = p; } });
	}
	{ // The Archivist: a shelf on two thin legs. It is taller than he is, and he has not put it down in years.
		FigureDef& d = def(Look::Archivist, "Archivist", 1.30f); d.p.upper = 32.f; d.p.fore = 31.f; Wear w; w.skin = Mat::PaperDim; w.top = w.sleeve = Mat::ClothBlue; w.trouser = Mat::Ink; w.trim = Mat::Ivory; w.belt = Mat::Leather; w.cut = 1; w.face = false; w.robe = true; w.longSleeve = true; w.hem = 74.f; w.flare = 0.62f; w.bulk = 0.76f; Body(d, w); d.main = Gear::QuillSaber; d.off = Gear::Ledger;
		With(d, Joint::Head, [](Builder& b)
		{
			// A blank sheet for a face, folded twice, with one line on it. Quills for hair.
			b.Ball(Mat::Ink, {-1.f, 0.f, 17.f}, {8.6f, 7.6f, 10.f}, 14, 10);
			for (const float s : {-1.f, 1.f}) { b.Quad(Mat::Ivory, {11.6f, 0.f, 31.f}, {5.6f, s * 9.6f, 30.f}, {4.f, s * 8.f, 4.f}, {11.f, 0.f, 0.f}, {1.f, s * 0.5f, 0.f}); b.Quad(Mat::Ivory, {11.6f, 0.f, 31.f}, {5.6f, s * 9.6f, 30.f}, {4.f, s * 8.f, 4.f}, {11.f, 0.f, 0.f}, {-1.f, s * -0.5f, 0.f}); Rod(b, Mat::Ink, {11.f, s * 1.8f, 18.4f}, {8.2f, s * 6.4f, 18.f}, 0.7f, 0.4f, 5); }
			for (int i = 0; i < 6; ++i) { const float z = 13.f - 2.f * static_cast<float>(i); Rod(b, Mat::Ink, {11.2f, 0.4f, z}, {9.4f, i % 3 == 2 ? 2.4f : 4.6f, z}, 0.18f, 0.18f, 4); Rod(b, Mat::Ink, {11.2f, -0.4f, z}, {9.4f, -4.4f, z}, 0.18f, 0.18f, 4); }
			Rng g(61); for (int i = 0; i < 11; ++i) { const float a = (95.f + 17.f * static_cast<float>(i)) * kDeg; const Vec3 o{std::cos(a) * 6.f - 1.f, std::sin(a) * 6.f, 23.f}, dir = Norm(Vec3(std::cos(a) * 0.9f, std::sin(a) * 0.9f, g.R(0.5f, 1.2f))); const float len = g.R(17.f, 27.f); Rod(b, Mat::PaperDim, o, o + dir * len, 0.6f, 0.2f, 5); const Vec3 s = Norm(Cross(dir, Vec3(0.f, 0.f, 1.f)), {0.f, 1.f, 0.f}); for (const float u : {-1.f, 1.f}) { b.Quad(i % 3 ? Mat::Ivory : Mat::Ink, o + dir * (len * 0.35f), o + dir * (len * 0.5f) + s * (u * 3.2f), o + dir * (len * 0.86f) + s * (u * 2.4f), o + dir * len, Cross(dir, s)); b.Quad(i % 3 ? Mat::Ivory : Mat::Ink, o + dir * (len * 0.35f), o + dir * (len * 0.5f) + s * (u * 3.2f), o + dir * (len * 0.86f) + s * (u * 2.4f), o + dir * len, Cross(dir, s) * -1.f); } }
		});
		Extra(d, Joint::Back, [](Builder& b)
		{
			// Six shelves in a frame, straps, and a ladder nobody has needed since he learned to bend his knees.
			constexpr float wide = 32.f, lo = -62.f, hi = 58.f; Rng g(23);
			for (const float s : {-1.f, 1.f}) { Plate(b, Mat::WoodDark, {-4.f, s * wide, (lo + hi) * 0.5f}, {11.f, 1.4f, (hi - lo) * 0.5f}); }
			Plate(b, Mat::WoodDark, {6.6f, 0.f, (lo + hi) * 0.5f}, {0.7f, wide, (hi - lo) * 0.5f}); Plate(b, Mat::WoodRed, {-4.f, 0.f, hi + 2.f}, {13.f, wide + 4.f, 2.f}); for (const float u : {-1.f, 1.f}) { Plate(b, Mat::RoofTile, {-4.f + u * 8.f, 0.f, hi + 8.f}, {10.f, wide + 7.f, 1.2f}, {u * -32.f, 0.f, 0.f}); for (int i = 0; i < 9; ++i) { const float y = -36.f + 9.f * static_cast<float>(i); Rod(b, Mat::RoofTile, {-4.f, y, hi + 14.6f}, {-4.f + u * 17.f, y, hi + 4.f}, 1.3f, 1.5f, 6); } }
			Rod(b, Mat::RoofRidge, {-4.f, -wide - 8.f, hi + 14.f}, {-4.f, wide + 8.f, hi + 14.f}, 2.2f, 2.2f, 8);
			for (int q = 0; q < 6; ++q)
			{
				const float z = lo + 20.f * static_cast<float>(q); Plate(b, Mat::WoodDark, {-4.f, 0.f, z}, {11.f, wide, 1.f});
				float y = -wide + 2.6f; const Mat cloth[5] = {Mat::ClothBlue, Mat::Leather, Mat::ClothRed, Mat::ClothCream, Mat::Ink};
				if (q == 2) { for (int i = 0; i < 10; ++i) { Rod(b, i % 3 ? Mat::Ivory : Mat::PaperDim, {4.f, -26.f + 5.8f * static_cast<float>(i), z + 4.f + (i % 2 ? 5.f : 0.f)}, {-14.f - g.R(0.f, 4.f), -26.f + 5.8f * static_cast<float>(i), z + 4.f + (i % 2 ? 5.f : 0.f)}, 2.4f, 2.4f, 8); } continue; }
				while (y < wide - 4.f) { const float t = g.R(1.2f, 3.f), tall = g.R(12.f, 17.f); if (!g.P(0.12f)) { Plate(b, cloth[g.I(5)], {-5.f, y + t, z + 1.f + tall * 0.5f}, {8.4f, t * 0.92f, tall * 0.5f}, {0.f, 0.f, g.P(0.2f) ? 7.f : 0.f}); Plate(b, Mat::Ivory, {-5.f, y + t, z + 1.6f + tall}, {7.6f, t * 0.7f, 0.5f}); } y += 2.f * t + 0.5f; }
			}
			for (int i = 0; i < 5; ++i) { const float y = -24.f + 12.f * static_cast<float>(i); b.Cloth(i % 2 ? Mat::PaperDim : Mat::Ivory, {{-15.f, y, lo + 14.f}, {-18.f, y + 1.f, lo - 4.f}, {-17.f, y - 2.f, lo - 26.f - 6.f * static_cast<float>(i % 3)}}, {0.f, 1.f, 0.f}, 6.f); }
			for (const float s : {-1.f, 1.f}) { b.Cloth(Mat::Leather, {{8.f, s * 11.f, 4.f}, {26.f, s * 13.f, -4.f}, {38.f, s * 11.f, -18.f}, {34.f, s * 12.f, -36.f}, {12.f, s * 13.f, -46.f}}, {0.f, 1.f, 0.f}, 4.f); }
		});
		With(d, Joint::Pelvis, [](Builder& b) { for (int i = 0; i < 9; ++i) { const float a = (24.f + 39.f * static_cast<float>(i)) * kDeg; const Vec3 o{std::cos(a), std::sin(a), 0.f}; b.Cloth(i % 3 ? Mat::Ivory : Mat::PaperDim, {o * 13.f + Vec3(0.f, 0.f, 6.f), o * 18.f + Vec3(0.f, 0.f, -20.f), o * 23.f + Vec3(0.f, 0.f, -52.f - 6.f * static_cast<float>(i % 4))}, Vec3(-o.y, o.x, 0.f), 5.f); } });
	}
	{ // Keeper of Fares: a pair of scales with a belly. The beam lies on his shoulders, and his hands are bigger than his head.
		FigureDef& d = def(Look::KeeperOfFares, "KeeperOfFares", 2.0f); d.p.shoulderW = 27.f; d.p.thigh = 40.f; d.p.shin = 38.f; d.p.hip = 86.f; d.p.waist = 20.f; d.p.hipW = 14.f; d.p.upper = 32.f; d.p.fore = 30.f;
		Wear w; w.skin = Mat::Skin; w.top = w.sleeve = Mat::ClothTeal; w.trouser = Mat::Hakama; w.trim = Mat::Gold; w.belt = Mat::Gold; w.boot = Mat::Ink; w.cut = 1; w.face = false; w.longSleeve = false; w.bulk = 1.5f; Body(d, w); d.main = Gear::None;
		With(d, Joint::Pelvis, [](Builder& b)
		{
			b.Ball(Mat::ClothTeal, {5.f, 0.f, 12.f}, {33.f, 35.f, 31.f}, 26, 18); Band(b, Mat::Gold, -8.f, 32.f, 33.f, 3.f, 4.f);
			// The purse, the ladle for shy passengers, and the hem of a very good coat.
			b.Ball(Mat::Leather, {30.f, 14.f, -16.f}, {8.f, 9.f, 11.f}, 12, 9); for (int i = 0; i < 6; ++i) { const float a = 60.f * static_cast<float>(i) * kDeg; b.Tube(Mat::Gold, {31.f + std::cos(a) * 3.f, 14.f + std::sin(a) * 3.4f, -6.f + static_cast<float>(i % 3)}, {31.f + std::cos(a) * 3.f, 14.f + std::sin(a) * 3.4f, -5.f + static_cast<float>(i % 3)}, 3.f, 3.f, 10, false, true); }
			Loft(b, Mat::ClothTeal, {{-6.f, 31.f, 32.f, 4.f}, {-22.f, 31.f, 33.f, 3.f}, {-38.f, 34.f, 37.f, 2.f}}, 34, 11, 0.06f, 16.f, 344.f); Loft(b, Mat::Gold, {{-37.f, 34.2f, 37.2f, 2.f}, {-40.f, 34.6f, 37.6f, 2.f}}, 34, 11, 0.06f, 16.f, 344.f);
		});
		With(d, Joint::Chest, [](Builder& b)
		{
			Loft(b, Mat::ClothTeal, {{-8.f, 25.f, 29.f, 4.f}, {8.f, 24.f, 30.f, 3.f}, {24.f, 19.f, 27.f}, {36.f, 11.f, 17.f}, {41.f, 7.f, 9.f}}, 22); for (int i = 0; i < 5; ++i) { const float z = 30.f - 9.f * static_cast<float>(i); b.Tube(Mat::Gold, {18.f + 2.6f * static_cast<float>(i) - 4.f, 0.f, z}, {20.f + 2.6f * static_cast<float>(i), 0.f, z}, 2.4f, 2.4f, 10, false, true); }
			// The beam. It tips a little toward whoever still owes something.
			Rod(b, Mat::WoodDark, {-12.f, -58.f, 45.f}, {-12.f, 58.f, 45.f}, 3.2f, 3.2f, 10); for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Gold, {-12.f, s * 58.f, 45.f}, {4.6f, 4.6f, 4.6f}, 10, 8); Rod(b, Mat::Gold, {-12.f, s * 12.f, 45.f}, {-12.f, s * 16.f, 45.f}, 4.2f, 4.2f, 10); DeltaPan(b, {-12.f, s * 55.f, 43.f}, {0.f, 0.f, -1.f}, 46.f, 19.f, Mat::Bronze); }
			for (int i = 0; i < 9; ++i) { const float a = 2.4f * static_cast<float>(i), q = 2.8f * std::sqrt(static_cast<float>(i)); b.Tube(Mat::Gold, {-12.f + std::cos(a) * q, 55.f + std::sin(a) * q, -8.f + 0.8f * static_cast<float>(i)}, {-12.f + std::cos(a) * q, 55.f + std::sin(a) * q, -6.6f + 0.8f * static_cast<float>(i)}, 3.8f, 3.8f, 10, false, true); } b.Ball(Mat::Rock, {-12.f, -55.f, -4.f}, {8.f, 9.f, 7.f}, 9, 7);
		});
		With(d, Joint::Head, [](Builder& b)
		{
			b.Ball(Mat::Skin, {1.f, 0.f, 13.f}, {10.6f, 10.4f, 10.4f}, 18, 12); b.Ball(Mat::Skin, {5.f, 0.f, 6.f}, {8.f, 10.f, 6.f}, 14, 9); b.Ball(Mat::Skin, {11.4f, 0.f, 12.4f}, {2.8f, 2.4f, 2.2f}, 9, 7);
			for (const float s : {-1.f, 1.f}) { Rod(b, Mat::Ink, {10.f, s * 2.2f, 16.f}, {9.f, s * 6.f, 15.2f}, 0.6f, 0.4f, 5); Rod(b, Mat::Snow, {12.6f, s * 1.f, 8.6f}, {10.4f, s * 9.f, 5.f}, 2.3f, 1.8f, 8); Rod(b, Mat::Snow, {10.4f, s * 9.f, 5.f}, {7.f, s * 14.f, 9.f}, 1.8f, 0.3f, 7); b.Ball(Mat::Skin, {1.f, s * 10.4f, 12.f}, {2.f, 1.4f, 3.f}, 8, 6); }
			// A flat hat with a coin for a badge.
			b.Lathe(Mat::Ink, {0.f, 0.f, 20.f}, {{25.f, 0.f}, {25.6f, 1.2f}, {11.f, 3.4f}, {10.4f, 11.f}, {9.f, 12.6f}, {0.01f, 13.f}}, 24); b.Lathe(Mat::Ink, {0.f, 0.f, 19.6f}, {{25.f, 0.4f}, {8.f, -0.4f}}, 24); Band(b, Mat::Gold, 25.f, 11.4f, 11.4f, 1.4f); b.Tube(Mat::Gold, {10.6f, 0.f, 27.6f}, {12.f, 0.f, 27.6f}, 3.6f, 3.6f, 14, false, true);
		});
		for (const bool left : {true, false})
		{
			// Mittens of flesh. The thumb closes last.
			With(d, left ? Joint::HandL : Joint::HandR, [left](Builder& b) { const float s = left ? -1.f : 1.f; b.Ball(Mat::Skin, {-1.f, 0.f, -9.f}, {8.4f, 11.f, 10.6f}, 16, 11); for (int i = 0; i < 4; ++i) { const float y = -8.f + 5.3f * static_cast<float>(i); Rod(b, Mat::Skin, {-3.f, y, -16.f}, {-11.f, y, -17.f}, 3.3f, 3.1f, 8); Rod(b, Mat::Skin, {-11.f, y, -17.f}, {-12.f, y, -10.f}, 3.1f, 2.7f, 8); b.Ball(Mat::Skin, {-11.f, y, -17.f}, {3.2f, 3.2f, 3.2f}, 8, 6); } Rod(b, Mat::Skin, {-2.f, -s * 9.f, -6.f}, {-11.f, -s * 9.f, -9.f}, 3.7f, 3.f, 8); b.Ball(Mat::Skin, {-11.f, -s * 9.f, -9.f}, {3.1f, 3.1f, 3.1f}, 8, 6); });
			With(d, left ? Joint::ForeL : Joint::ForeR, [](Builder& b) { Loft(b, Mat::Skin, {{0.f, 8.4f, 8.4f}, {-12.f, 9.6f, 9.4f}, {-24.f, 8.f, 8.f}, {-30.f, 7.f, 7.f}}, 14); Band(b, Mat::Gold, -25.f, 9.f, 9.f, 2.f); });
			With(d, left ? Joint::ArmL : Joint::ArmR, [](Builder& b) { Loft(b, Mat::ClothTeal, {{4.f, 8.f, 8.f}, {-6.f, 12.f, 12.f}, {-20.f, 13.6f, 13.4f}, {-27.f, 15.4f, 15.2f}}, 18, 8, 0.05f); Loft(b, Mat::Gold, {{-26.4f, 15.6f, 15.4f}, {-28.6f, 15.8f, 15.6f}}, 18, 8, 0.05f); });
		}
	}
}
