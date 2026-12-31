// The Cave Listener. Modelled with its ears up and out to the sides and its mouth shut. The ears fold back against the skull.
struct CaveListenerBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		d.lidOn[0] = d.lidOn[1] = Joint::Head; d.lid = {-1.f, 6.f, 9.f}; d.lidTurn = 70.f; d.lidRattle = 1.f;
		d.jaw = {3.f, 0.f, 3.f};
		// The longest strips of its skirt, in front and behind.
		Hang(d, Joint::Pelvis, {15.f, 0.f, 4.f}, 34.f, 4.f, {1.f, 0.f, 0.f}, 10.f); Hang(d, Joint::Pelvis, {-15.f, 0.f, 4.f}, 34.f, 4.f, {-1.f, 0.f, 0.f}, 10.f);
	}
	/** Something round that follows a line lying in the plane of the blow. `radii` gives for a point of the line and an angle how far it reaches sideways and upwards. */
	template <typename F> static void Swept(Builder& b, Mat m, const std::vector<Vec3>& line, int sides, F&& radii)
	{
		MeshPart& p = b.Part(m); const uint32_t at = static_cast<uint32_t>(p.pos.size()), wide = static_cast<uint32_t>(sides + 1); const size_t n = line.size(); const float tile = GetMat(m).tile; float run = 0.f; std::vector<Vec3> pos;
		for (size_t i = 0; i < n; ++i)
		{
			const Vec3 d = Norm(line[std::min(i + 1, n - 1)] - line[i ? i - 1 : 0]), side{-d.y, d.x, 0.f};
			for (int s = 0; s <= sides; ++s) { const float a = 2.f * kPi * static_cast<float>(s % sides) / static_cast<float>(sides); const Vec2 r = radii(static_cast<int>(i), a); pos.push_back(line[i] + side * (std::cos(a) * r.x) + Vec3(0.f, 0.f, std::sin(a) * r.y)); }
		}
		const auto At = [&](size_t i, int s) -> const Vec3& { return pos[i * wide + static_cast<size_t>((s + sides) % sides)]; };
		for (size_t i = 0; i < n; ++i)
		{
			if (i) { run += Dist(line[i], line[i - 1]); }
			for (int s = 0; s <= sides; ++s)
			{
				Vec3 up = Norm(Cross(At(i, s + 1) - At(i, s - 1), At(std::min(i + 1, n - 1), s) - At(i ? i - 1 : 0, s)), {0.f, 0.f, 1.f}); if (Dot(up, At(i, s) - line[i]) < 0.f) { up = -up; }
				p.pos.push_back(At(i, s)); p.nrm.push_back(up); p.uv.push_back({run / tile, static_cast<float>(s) / static_cast<float>(sides) * 12.f / tile});
			}
		}
		for (uint32_t i = 0; i + 1 < static_cast<uint32_t>(n); ++i)
		{
			for (uint32_t s = 0; s + 1 < wide; ++s)
			{
				const uint32_t c = at + i * wide + s;
				for (const std::array<uint32_t, 3>& t : {std::array<uint32_t, 3>{c, c + 1, c + wide}, std::array<uint32_t, 3>{c + 1, c + wide + 1, c + wide}})
				{
					const Vec3 cr = Cross(p.pos[t[1]] - p.pos[t[0]], p.pos[t[2]] - p.pos[t[0]]); if (Dot(cr, cr) < 1e-6f) { continue; }
					const bool turn = Dot(cr, p.nrm[t[0]] + p.nrm[t[1]] + p.nrm[t[2]]) > 0.f; p.idx.insert(p.idx.end(), {t[0], turn ? t[2] : t[1], turn ? t[1] : t[2]});
				}
			}
		}
	}
	/** One turn of cord round the place where beak and bone cross. */
	static void Turn(Builder& b, const Vec3& at, const Vec3& along, float reach, float high, float r)
	{
		constexpr int kSteps = 12; Vec3 last;
		for (int i = 0; i <= kSteps; ++i) { const float a = 2.f * kPi * static_cast<float>(i) / static_cast<float>(kSteps), c = std::cos(a), s = std::sin(a); const Vec3 p = at + along * (std::copysign(std::pow(std::fabs(c), 0.7f), c) * reach) + Vec3(0.f, 0.f, std::copysign(std::pow(std::fabs(s), 0.7f), s) * high); if (i) { const Vec3 lap = Norm(p - last) * (r * 0.5f); b.Tube(Mat::Rope, last - lap, p + lap, r, r, 5, false, false); } last = p; }
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear g, Builder& b)
	{
		if (g != Gear::HollowPicks) { return false; }
		// The shin of something large, bored through like a flute: he knocks with one end and hears with the other. Behind the hand it still has its joint.
		std::vector<Vec3> bone; constexpr int kBone = 26; for (int i = 0; i <= kBone; ++i) { const float u = static_cast<float>(i) / static_cast<float>(kBone), x = -15.5f + 57.f * (u - 0.10f * std::sin(2.f * kPi * u)); /* closer together at the ends */ bone.push_back({x, 0.08f * std::sin((x + 6.f) * 0.075f), 0.f}); }
		Swept(b, Mat::Sand, bone, 12, [&](int i, float a)
		{
			const float x = bone[static_cast<size_t>(i)].x, end = std::exp(-(x + 13.6f) * (x + 13.6f) / 5.f), far = std::exp(-(x - 41.f) * (x - 41.f) / 40.f), close = i == 0 ? 0.25f : i == 1 ? 0.72f : i == kBone ? 0.55f : 1.f;
			const float r = 1.42f + 0.010f * (x + 12.f) + 1.0f * end + 0.75f * far + 0.025f * std::cos(3.f * a + 0.05f * x), split = 1.f - 0.30f * end * std::pow(std::fabs(std::cos(a)), 8.f);
			return Vec2{(r + 0.55f * end) * close, r * split * close};
		});
		// Four holes for the fingers of somebody who still knew a tune. Each has a worn rim.
		for (int i = 0; i < 4; ++i) { const float x = 12.f + 4.7f * static_cast<float>(i), z = 1.62f + 0.010f * (x + 12.f); b.Lathe(Mat::Mask, {x, 0.f, z - 0.2f}, {{1.05f, 0.f}, {0.90f, 0.27f}, {0.62f, 0.10f}}, 9); b.Lathe(Mat::Ink, {x, 0.f, z - 0.4f}, {{0.65f, 0.31f}, {0.01f, 0.30f}}, 8); }
		// Tallies: every stroke somebody who knocked.
		for (int i = 0; i < 11; ++i) { const float x = 10.6f + 1.15f * static_cast<float>(i) + (i > 4 ? 0.9f : 0.f) + (i > 8 ? 0.9f : 0.f), a = -0.6f + 0.05f * static_cast<float>(i % 3), r = 1.41f + 0.010f * (x + 12.f); const float tilt = i == 4 ? 1.1f : 0.f; Rod(b, Mat::Ink, {x - tilt, -std::cos(a - 0.45f) * r, std::sin(a - 0.45f) * r}, {x + tilt, -std::cos(a + 0.45f) * r, std::sin(a + 0.45f) * r}, 0.13f, 0.09f, 4); }
		// The grip: a strap of leather wound on, tied off with cord at both ends.
		PillarBearerBody::Wound(b, Mat::Leather, -10.6f, 7.6f, 1.62f, 2.3f, 0.34f); for (const float x : {-10.9f, 7.9f}) { PillarBearerBody::Corded(b, x - 0.8f, x + 0.8f, 1.76f, 3); }
		// A loop for the wrist, through the hole in the joint.
		{ Vec3 last{-13.6f, 0.f, 1.2f}; for (int i = 1; i <= 12; ++i) { const float u = static_cast<float>(i) / 12.f, a = u * 2.f * kPi; const Vec3 p{-13.6f - 5.2f * (1.f - std::cos(a)) * 0.8f, 1.5f * std::sin(a), 1.2f * std::cos(a) - 2.2f * std::sin(u * kPi)}; const Vec3 lap = Norm(p - last) * 0.15f; b.Tube(Mat::Leather, last - lap, p + lap, 0.34f, 0.34f, 5, false, false); last = p; } }
		// The beak. Flint is not ground but struck: every blow has left a hollow with a sharp border.
		{
			constexpr int kRows = 15; Rng chip(17u); std::vector<std::array<Vec3, 6>> rows;
			for (int i = 0; i <= kRows; ++i)
			{
				const float u = static_cast<float>(i) / static_cast<float>(kRows); const Vec3 c{36.6f - 13.6f * u * u, -4.6f + 41.f * u, 0.f}; const Vec3 d = Norm(Vec3(-27.2f * u, 41.f, 0.f)), s{-d.y, d.x, 0.f};
				const float w = (4.5f - 1.1f * u) * std::pow(1.f - u, 0.62f) + 0.06f, h = (2.3f - 0.5f * u) * std::pow(1.f - u, 0.55f) + 0.05f, bite = 0.42f * (1.f - u);
				const float in = i % 2 ? 0.f : bite, top = chip.R(-0.35f, 0.35f) * w, low = chip.R(-0.35f, 0.35f) * w;
				rows.push_back({c + s * (w - in + chip.R(-0.2f, 0.2f) * bite), c + s * (w * 0.45f + top) + Vec3(0.f, 0.f, h * chip.R(0.72f, 1.f)), c + s * (-w * 0.42f + top) + Vec3(0.f, 0.f, h * chip.R(0.80f, 1.05f)), c - s * (w - (bite - in) + chip.R(-0.2f, 0.2f) * bite), c + s * (-w * 0.40f + low) - Vec3(0.f, 0.f, h * chip.R(0.80f, 1.05f)), c + s * (w * 0.45f + low) - Vec3(0.f, 0.f, h * chip.R(0.72f, 1.f))});
			}
			for (size_t i = 0; i + 1 < rows.size(); ++i)
			{
				for (size_t k = 0; k < 6; ++k)
				{
					const Vec3 p = rows[i][k], q = rows[i][(k + 1) % 6], r = rows[i + 1][(k + 1) % 6], t = rows[i + 1][k], mid = (rows[i][0] + rows[i][3] + rows[i + 1][0] + rows[i + 1][3]) * 0.25f, out = (p + q + r + t) * 0.25f - mid, hollow = (p + q + r + t) * 0.25f - Norm(out) * (0.16f * std::min(2.f, Len(out)));
					b.Tri(Mat::Basalt, p, q, hollow, out); b.Tri(Mat::Basalt, q, r, hollow, out); b.Tri(Mat::Basalt, r, t, hollow, out); b.Tri(Mat::Basalt, t, p, hollow, out);
				}
			}
			for (size_t k = 1; k < 5; ++k) { b.Tri(Mat::Basalt, rows[0][0], rows[0][k], rows[0][k + 1], {0.f, -1.f, 0.f}); }
			// The edge lets a little light through, as flint does where it is thin.
			for (size_t i = 0; i + 1 < rows.size(); ++i) { for (const size_t k : {size_t(0), size_t(3)}) { const Vec3 in = rows[i][3 - k] - rows[i][k], in2 = rows[i + 1][3 - k] - rows[i + 1][k]; for (const float z : {1.f, -1.f}) { const Vec3 up{0.f, 0.f, z * (0.12f + 0.09f * Len(in) * 0.6f)}; b.Quad(Mat::Rock, rows[i][k], rows[i + 1][k], rows[i + 1][k] + in2 * 0.085f + up, rows[i][k] + in * 0.085f + up, {0.f, 0.f, z}); } } }
		}
		// The blunt end he knocks with: the burr of an antler, polished by the rock.
		{
			std::vector<Vec3> l; for (int i = 0; i <= 14; ++i) { const float u = static_cast<float>(i) / 14.f; l.push_back({36.6f + 0.6f * u, -2.6f - 11.6f * u, 0.f}); }
			Swept(b, Mat::Sand, l, 14, [](int i, float a) { const float u = static_cast<float>(i) / 14.f, burr = std::exp(-(u - 0.72f) * (u - 0.72f) / 0.006f), r = 2.3f + 0.7f * u + burr * (0.75f + 0.35f * std::sin(9.f * a)) + (u < 0.62f ? 0.14f * std::sin(7.f * a + 5.f * u) : 0.f), end = i == 14 ? 0.05f : i == 13 ? 0.62f : i == 12 ? 0.88f : 1.f; return Vec2{r * end, r * end}; });
		}
		// Lashed crosswise and then round and round, and tied on top.
		for (int i = 0; i < 4; ++i) { const float o = -1.5f + 1.f * static_cast<float>(i); for (const float s : {-1.f, 1.f}) { const Vec3 way = Norm(Vec3(1.f, s * 0.95f, 0.f)); Turn(b, Vec3(36.6f, 0.f, 0.f) + Vec3(-way.y, way.x, 0.f) * o, way, 4.5f, 2.75f + 0.12f * static_cast<float>(i % 2), 0.46f); } }
		PillarBearerBody::Corded(b, 28.6f, 32.4f, 2.30f, 4); PillarBearerBody::Corded(b, 40.2f, 42.2f, 2.50f, 2);
		b.Ball(Mat::Rope, {35.4f, 1.f, 3.2f}, {1.2f, 1.0f, 0.75f}, 10, 7); Rod(b, Mat::Rope, {35.f, 1.4f, 3.2f}, {32.6f, 3.4f, 3.f}, 0.42f, 0.3f, 6); Rod(b, Mat::Rope, {35.2f, 0.4f, 3.2f}, {33.f, -2.2f, 3.1f}, 0.42f, 0.3f, 6);
		return true;
	}
};
