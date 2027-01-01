// Shapes that more than one set is cut from. Angles on limbs: 0 is the outside of an arm and the front of a shin, 90 the front of an arm and the outside of a shin.
#pragma once
#include "Tailor.h"

namespace ab
{
inline std::string At(const char* cloth, int stage) { return std::string(cloth) + "@" + static_cast<char>('0' + stage); }
inline Vec3 Aside(const Vec3& v, float s) { return {v.x, v.y * s, v.z}; }

/** Rings along a limb from `u0` to `u1` of its length, the same way round on both sides. */
inline std::vector<Ring3> Rings(const Vec3& a, const Vec3& b, const Vec3& front, const Vec3& side, float u0, float u1, int n)
{
	std::vector<Ring3> out; const Vec3 axis = Norm(b - a), f = Norm(front - axis * Dot(front, axis)); Vec3 s = Cross(axis, f); if (Dot(s, side) < 0.f) { s = -s; }
	for (int i = 0; i < n; ++i) { out.push_back({Mix(a, b, Lerp(u0, u1, static_cast<float>(i) / static_cast<float>(n - 1))), axis, f, s}); }
	return out;
}
inline std::vector<Ring3> ForeRings(const Tailor& t, int s, float u0, float u1, int n = 12) { const Limb3 l = LimbOf(*t.on.ren, s); return Rings(l.elbow, l.wrist, {0.f, static_cast<float>(s), 0.45f}, {1.f, 0.f, 0.7f}, u0, u1, n); }
inline std::vector<Ring3> ArmRings(const Tailor& t, int s, float u0, float u1, int n = 12) { const Limb3 l = LimbOf(*t.on.ren, s); return Rings(l.shoulder, l.elbow, {0.f, static_cast<float>(s), 0.45f}, {1.f, 0.f, 0.f}, u0, u1, n); }
inline std::vector<Ring3> ShinRings(const Tailor& t, int s, float u0, float u1, int n = 12) { const Limb3 l = LimbOf(*t.on.ren, s); return Rings(l.knee, l.ankle, {1.f, 0.f, 0.f}, {0.f, static_cast<float>(s), 0.f}, u0, u1, n); }
/** Level rings around the trunk, from height `z0` to `z1`. */
inline std::vector<Ring3> Level(float z0, float z1, int n = 14, float x = 4.f) { std::vector<Ring3> out; for (int i = 0; i < n; ++i) { out.push_back({{x, 0.f, Lerp(z0, z1, static_cast<float>(i) / static_cast<float>(n - 1))}, {0.f, 0.f, z1 > z0 ? 1.f : -1.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}}); } return out; }

/** How wide trousers may be at a height so that a greave of ordinary size closes over them. */
inline float Taper(float z) { return z > 84.f ? 99.f : z > 66.f ? Lerp(14.f, 21.f, (z - 66.f) / 18.f) : z > 46.f ? Lerp(7.6f, 14.f, (z - 46.f) / 20.f) : Lerp(5.9f, 7.6f, Clamp01((z - 22.f) / 24.f)); }
/** The smallest radius that is clear of boot, calf and trousers at a height. */
inline float Calf(float z) { return z > 46.f ? Taper(z) + 0.8f : Lerp(7.4f, 8.5f, Clamp01((z - 14.f) / 32.f)); }

/** A sleeve over the whole fore arm, from under the cuff to the wrist. */
inline Shell Bracer(Tailor& t, int s, const std::string& cloth, float u0 = 0.24f, float u1 = 1.02f, float lift = 0.7f, std::function<float(float, float, float)> shape = nullptr, float thick = 0.5f, int rows = 14)
{
	Winding w; w.path = ForeRings(t, s, u0, u1); w.over = OverFore | OverWrist; w.side = s; w.lift = lift; w.cols = 32; w.rows = rows; w.shape = std::move(shape); w.thick = thick; w.base = 3.2f; w.follow = OverFore; return t.Wind(cloth, w);
}
/** A tube or a plate around a shin. `u` runs from the knee at 0 to the ankle at 1. */
inline Shell Greave(Tailor& t, int s, const std::string& cloth, float u0, float u1, float a0, float a1, float lift = 0.4f, std::function<float(float, float, float)> shape = nullptr, float thick = 0.6f, int rows = 14, int cols = 32)
{
	const Limb3 l = LimbOf(*t.on.ren, s);
	Winding w; w.path = ShinRings(t, s, u0, u1); w.over = OverBoot; w.side = s; w.a0 = a0; w.a1 = a1; w.cols = cols; w.rows = rows; w.thick = thick; w.follow = OverLegs | OverBoot;
	// The straps of his own boots are under it, and the foot begins where it ends.
	w.shape = [=](float u, float a, float own) { const float z = Lerp(l.knee.z, l.ankle.z, Lerp(u0, u1, u)), c = Calf(z), r = std::max(c, std::min(own + 0.5f, c + 2.6f)) + lift; return shape ? shape(u, a, r) : r; };
	// Below the knee everything belongs to the shin. The cloth there would bend it.
	w.hang = [s, l](const Vec3& p, const Pull& own) { const int shin = s < 0 ? 10 : 13; return Blend(own, Bone(shin), Smooth(l.knee.z + 4.f, l.knee.z - 5.f, p.z) * Smooth(l.ankle.z + 1.f, l.ankle.z + 7.f, p.z)); };
	return t.Wind(cloth, w);
}
/** A cap over the knee, between thigh and shin. */
inline Shell Knee(Tailor& t, int s, const std::string& cloth, float high, float wide, float out, float point = 0.f, float thick = 0.6f)
{
	const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 up{0.f, 0.f, 1.f};
	Winding w; w.path = Rings(l.knee + up * high, l.knee - up * high, {1.f, 0.f, 0.f}, {0.f, static_cast<float>(s), 0.f}, 0.f, 1.f, 8); w.a0 = -wide; w.a1 = wide; w.cols = 16; w.rows = 9; w.thick = thick;
	w.shape = [=](float u, float a, float) { const float e = 1.f - std::pow(std::fabs(2.f * u - 1.f), 2.2f), f = 1.f - std::pow(std::fabs(a) / wide, 2.5f); return Taper(l.knee.z + high * (1.f - 2.f * u)) + 0.9f + out * std::min(e, 1.f) * (0.35f + 0.65f * f) + point * e * f * f; };
	w.bone = s < 0 ? 25 : 26; return t.Wind(cloth, w);
}
/** One plate of a shoulder guard. `u` runs down the upper arm, `wide` is half its opening. */
inline Shell Pauldron(Tailor& t, int s, const std::string& cloth, float u0, float u1, float wide, float lift0, float lift1, float turn = 0.f, std::function<float(float, float, float)> shape = nullptr, float thick = 0.7f, int rows = 9, int cols = 24)
{
	Winding w; w.path = ArmRings(t, s, u0, u1, 9); w.over = OverSleeve; w.side = s; w.base = 7.2f; w.a0 = -wide + turn; w.a1 = wide + turn; w.cols = cols; w.rows = rows; w.thick = thick; w.follow = OverSleeve | OverTorso;
	w.shape = [=](float u, float a, float r) { const float q = r + Lerp(lift0, lift1, u); return shape ? shape(u, a, q) : q; };
	return t.Wind(cloth, w);
}
/** The round of the shoulder, closed over the top: a dome on the joint. */
inline Shell Spaulder(Tailor& t, int s, const std::string& cloth, float r, float l0, const Vec3& off = {}, std::function<float(float, float, float)> shape = nullptr, float thick = 0.7f)
{
	const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 pole = Norm(Vec3(0.f, static_cast<float>(s) * 0.72f, 0.69f)), x{1.f, 0.f, 0.f}, y = Cross(pole, x); const Vec3 at = l.shoulder + Aside(off, static_cast<float>(s));
	Tailor::Cap c; c.over = 0; c.at = at; c.l0 = l0; c.cols = 28; c.rows = 12; c.thick = thick; c.lift = r; c.shape = std::move(shape);
	c.move = [=](float lat, float a, const Vec3& p) { const float d = Dist(p, at); return at + (x * (std::cos(lat * kDeg) * std::cos(a * kDeg)) + y * (std::cos(lat * kDeg) * std::sin(a * kDeg)) + pole * std::sin(lat * kDeg)) * d; };
	const Measures& m = t.on; c.hang = [s, &m](const Vec3& p, const Pull&) { return Blend(m.Near(p, OverSleeve | OverTorso, s), Bone(s < 0 ? 17 : 18), 0.5f); };
	return t.Dome(cloth, c);
}
/** Cloth or plates hanging from the waist, one side at a time, so that each goes with its own leg. Angles from the front, outward. `hem` is the height of the lower edge. */
inline Shell Skirt(Tailor& t, int s, const std::string& cloth, float z0, std::function<float(float a)> hem, float a0, float a1, float lift, float flare, int folds = 0, float deep = 0.f, float thick = 0.4f, int rows = 20, int cols = 32)
{
	float low = z0 - 1.f; for (float a = a0; a <= a1; a += 2.f) { low = std::min(low, hem(a)); }
	Winding w; w.path = Level(z0, low, 20); for (Ring3& r : w.path) { r.side.y = static_cast<float>(s); } w.over = OverLegs | OverSash; w.a0 = a0; w.a1 = a1; w.cols = cols; w.rows = rows; w.thick = thick; w.follow = OverLegs; w.side = 0;
	w.ends = [=](float a, float& u0, float& u1) { u0 = 0.f; u1 = (z0 - hem(a)) / (z0 - low); };
	// What falls over the knee leaves room there for a knee cap of another set.
	const float room = low < 58.f ? 3.f : 0.f;
	w.shape = [=](float u, float a, float r) { return r + lift + flare * u * u + room * Smooth(68.f, 56.f, Lerp(z0, low, u)) * Smooth(100.f, 65.f, a) + (folds ? deep * (0.25f + 0.75f * u) * (0.5f + 0.5f * std::cos(a * kDeg * static_cast<float>(folds))) : 0.f); };
	const Measures& m = t.on; w.hang = [&m, s](const Vec3& p, const Pull&)
	{
		// Above the knee it follows the cloth under it. Further down the front keeps to the thigh, because the shin folds away behind it.
		const Pull leg = m.Near({p.x, p.y * static_cast<float>(s) < 1.f ? static_cast<float>(s) : p.y, p.z}, OverLegs, s); return Blend(leg, Bone(s < 0 ? 9 : 12), Smooth(62.f, 48.f, p.z) * Smooth(0.f, 9.f, p.x) * 0.8f);
	};
	return t.Wind(cloth, w);
}
/** Overlapping leaves, scales or feathers in rows down a shell. `each` may change one before it is put on. */
inline void Rows(Tailor& t, const std::string& cloth, const Shell& on, float v0, float v1, int rows, float h0, float h1, int count, Frond f, float lean = 14.f, const std::function<void(Frond&, int, float)>& each = nullptr)
{
	const int k = t.lod == 2 ? 2 : 1;
	for (int r = 0; r < rows; r += 1)
	{
		const float v = rows > 1 ? Lerp(v0, v1, static_cast<float>(r) / static_cast<float>(rows - 1)) : v0;
		for (int i = 0; i < count; i += k)
		{
			const float h = Lerp(h0, h1, (static_cast<float>(i) + (r % 2 ? 0.5f : 0.f)) / static_cast<float>(count)); if (h > std::max(h0, h1) + 1e-3f) { continue; }
			Frond g = f; g.width *= static_cast<float>(k); const Vec3 down = Norm(on.At(std::min(1.f, v + 0.05f), h) - on.At(std::max(0.f, v - 0.05f), h)), out = on.Out(v, h);
			g.at = on.At(v, h) + out * 0.25f; g.along = Norm(down * std::cos(lean * kDeg) + out * std::sin(lean * kDeg)); g.out = out; g.pull = on.Hang(v, h); if (each) { each(g, r, h); } t.Grow(cloth, g);
		}
	}
}
/** A strap with a buckle, across a shell. */
inline void Strap(Tailor& t, const std::string& hide, const std::string& metal, const Shell& on, float v0, float h0, float v1, float h1, float wide, float buckle)
{
	const int n = t.Detail(24, 6); std::vector<Vec3> mid, out; std::vector<Pull> w;
	SkinSheet& s = t.Sheet(hide); const uint32_t first = static_cast<uint32_t>(s.pos.size());
	for (int i = 0; i <= n; ++i) { const float k = static_cast<float>(i) / static_cast<float>(n), v = Lerp(v0, v1, k), h = Lerp(h0, h1, k); out.push_back(on.Out(v, h)); mid.push_back(on.At(v, h) + out.back() * 0.45f); w.push_back(on.Hang(v, h)); }
	for (int i = 0; i <= n; ++i)
	{
		const size_t k = static_cast<size_t>(i); const Vec3 go = Norm(mid[std::min(k + 1, mid.size() - 1)] - mid[k ? k - 1 : 0]), side = Norm(Cross(go, out[k]));
		const float across[4] = {-0.5f, -0.42f, 0.42f, 0.5f}, high[4] = {-0.5f, 0.f, 0.f, -0.5f};
		for (int j = 0; j < 4; ++j) { s.pos.push_back(mid[k] + side * (across[j] * wide) + out[k] * high[j]); s.nrm.push_back(Norm(out[k] + side * (j == 0 ? -1.2f : j == 3 ? 1.2f : 0.f))); s.uv.push_back({static_cast<float>(i) * 0.06f, across[j] * wide * 0.05f}); s.shade.push_back(200); s.pull.push_back(w[k]); }
	}
	for (int i = 0; i < n; ++i) { for (uint32_t j = 0; j < 3; ++j) { const uint32_t a = first + static_cast<uint32_t>(i) * 4 + j; for (const std::array<uint32_t, 3>& q : {std::array<uint32_t, 3>{a, a + 1, a + 4}, std::array<uint32_t, 3>{a + 1, a + 5, a + 4}}) { const Vec3 cr = Cross(s.pos[q[1]] - s.pos[q[0]], s.pos[q[2]] - s.pos[q[0]]); if (Dot(cr, s.nrm[q[0]] + s.nrm[q[1]] + s.nrm[q[2]]) > 0.f) { s.idx.insert(s.idx.end(), {q[0], q[2], q[1]}); } else { s.idx.insert(s.idx.end(), {q[0], q[1], q[2]}); } } } }
	if (buckle >= 0.f) { t.Plate(metal, on, Lerp(v0, v1, buckle), Lerp(h0, h1, buckle), {0.45f, wide * 0.5f, wide * 0.62f}, 0.7f); }
}
/** His own jacket in another cloth, with its collar, cuffs and hem. It is under everything that goes on the chest, so there is never a gap. */
inline void Jacket(Tailor& t, const char* body, const char* edge, float grow = 0.25f) { t.Copy(Under::Top, body, grow, nullptr, "ivory"); for (const char* part : {"ink", "rib"}) { t.Copy(Under::Top, edge, grow, nullptr, part); } }
inline void Sash(Tailor& t, const char* sash, const char* belt, float grow = 0.25f, bool ends = true) { t.Copy(Under::Sash, sash, grow, nullptr, "ink"); t.Copy(Under::Sash, belt, grow, [ends](Vec3& p, const Vec3&) { return ends || p.x < 16.5f || p.z > 97.5f; }, "brown"); }
/** His own boots in another hide. */
inline void Boots(Tailor& t, const char* hide, const char* sole, float grow = 0.1f, const char* strap = nullptr) { t.Copy(Under::Boot, hide, grow, nullptr, "blackleather"); t.Copy(Under::Boot, hide, 0.f, nullptr, "ink"); t.Copy(Under::Boot, sole, 0.f, nullptr, "rubber"); if (strap) { t.Copy(Under::Boot, strap, grow, nullptr, "leather"); t.Copy(Under::Boot, "steel", grow, nullptr, "steel"); } }
/** Level rings over shoulders and back, for capes and collars. */
inline Shell Mantle(Tailor& t, const std::string& cloth, float z0, std::function<float(float a)> hem, float a0, float a1, float lift, float flare, int folds = 0, float deep = 0.f, uint32_t over = OverTorso | OverSleeve, float thick = 0.5f, int rows = 14, int cols = 56)
{
	float low = z0 - 1.f; for (float a = a0; a <= a1; a += 3.f) { low = std::min(low, hem(a)); }
	Winding w; w.path = Level(z0, low, 16); w.over = over; w.a0 = a0; w.a1 = a1; w.cols = cols; w.rows = rows; w.thick = thick; w.follow = OverTorso | OverSleeve; w.base = 9.f;
	w.ends = [=](float a, float& u0, float& u1) { u0 = 0.f; u1 = (z0 - hem(a)) / (z0 - low); };
	w.shape = [=](float u, float a, float r) { return r + lift + flare * u * u + (folds ? deep * (0.2f + 0.8f * u) * (0.5f + 0.5f * std::cos(a * kDeg * static_cast<float>(folds))) : 0.f); };
	return t.Wind(cloth, w);
}
/** The loose end of a hood that lies round the scarf. It leaves the front open, and the teal in sight. */
inline Shell Cowl(Tailor& t, const std::string& cloth, float z0, float z1, float gap, float lift, float flare, std::function<float(float, float, float)> shape = nullptr)
{
	Winding w; w.path = Level(z0, z1, 12); w.over = OverScarf | OverHair | OverSkull; w.a0 = gap; w.a1 = 360.f - gap; w.cols = 44; w.rows = 12; w.thick = 0.5f; w.base = 12.f; w.follow = OverScarf | OverTorso;
	// Its upper edge is tucked in under the hood or the helmet.
	w.shape = [=](float u, float a, float r) { const float q = Lerp(std::min(r, 10.8f), r + lift + flare * u * u, Smooth(0.f, 0.26f, u)); return shape ? shape(u, a, q) : q; };
	w.hang = [](const Vec3& p, const Pull& own) { return Blend(own, Bone(2), Smooth(157.f, 168.f, p.z)); };
	return t.Wind(cloth, w);
}
/** A hood over hair and head, open at the face from ear to ear up to latitude `brow`. */
inline Shell Hood(Tailor& t, const std::string& cloth, float lift, float gap, float brow, std::function<float(float, float, float)> shape = nullptr, uint32_t over = OverSkull | OverHair, float l0 = -42.f)
{
	Tailor::Cap c; c.over = over; c.l0 = l0; c.lift = lift; c.cols = 56; c.rows = 22; c.shape = std::move(shape);
	c.span = [gap, brow](float l, float& a0, float& a1) { const float k = l <= 0.f ? 1.f : std::sqrt(std::max(0.f, 1.f - (l / brow) * (l / brow))); a0 = gap * k; a1 = 360.f - gap * k; };
	return t.Dome(cloth, c);
}
/** How far up a hood its open edge runs, before the two sides meet over the brow. */
inline float Brow(float brow, float l0 = -42.f) { return (brow - l0) / (90.f - l0) - 0.03f; }
/** Only the locks that hang over his brow, for helmets that are closed behind. */
inline void Fringe(Tailor& t, float low, float high, float front = 9.f) { t.Copy(Under::Hair, "hair", 0.f, [=](Vec3& p, const Vec3&) { return p.x > front && p.z > low && p.z < high; }); }
/** His hair, drawn in under a helmet: nothing of it stands out above latitude `low`. */
inline void Hair(Tailor& t, float room, float low = 90.f)
{
	const Vec3 at{5.f, 0.f, 173.f}; const Measures& m = t.on;
	t.Copy(Under::Hair, "hair", 0.f, low > 89.f ? std::function<bool(Vec3&, const Vec3&)>() : [&, room, low](Vec3& p, const Vec3&)
	{
		const Vec3 d = p - at; const float r = Len(d), l = std::asin(Clamp(d.z / r, -1.f, 1.f)) / kDeg, most = m.Reach(at, d * (1.f / r), OverSkull) + room;
		if (l > low && r > most) { p = at + d * (Lerp(r, most, Smooth(low, low + 10.f, l)) / r); } return true;
	});
}
} // namespace ab
