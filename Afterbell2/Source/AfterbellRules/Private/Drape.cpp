#include "ab/Drape.h"

// Cloth that hangs from armor. A net of points held together by short links, which falls, is blown about, and lies on him.
namespace ab
{
namespace
{
constexpr int kMostChains = 9;
constexpr float kFall = 620.f;
Vec3 Nearest(const Vec3& a, const Vec3& b, const Vec3& p) { const Vec3 d = b - a; const float l = Dot(d, d); return a + d * (l > 1e-4f ? Clamp01(Dot(p - a, d) / l) : 0.f); }
Vec3 Curve(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, float f) { return (b * 2.f + (c - a) * f + (a * 2.f - b * 5.f + c * 4.f - d) * (f * f) + (b * 3.f - a - c * 3.f + d) * (f * f * f)) * 0.5f; }
} // namespace

void Drape::Bars(const Animator& a, const PoseInput& in, std::vector<Bar>& out)
{
	out.clear(); const float k = a.scale;
	const Frame3 hip = a.World(Joint::Pelvis), chest = a.World(Joint::Chest);
	// The trunk is wider than it is deep, so it takes two bars side by side.
	for (const float y : {-6.5f, 6.5f}) { out.push_back({hip.Apply(Vec3(1.5f, y, -4.f) * k), chest.Apply(Vec3(1.f, y * 1.2f, 30.f) * k), 13.2f * k}); }
	for (const bool r : {false, true})
	{
		const Vec3 knee = a.World(r ? Joint::ShinR : Joint::ShinL).pos, foot = a.World(r ? Joint::FootR : Joint::FootL).pos;
		out.push_back({a.World(r ? Joint::LegR : Joint::LegL).pos, knee, 11.5f * k}); out.push_back({knee, foot, 9.5f * k});
	}
	const Frame3 head = a.World(Joint::Head); out.push_back({head.Apply(Vec3(1.f, 0.f, -2.f) * k), head.Apply(Vec3(2.f, 0.f, 9.f) * k), 11.f * k});
	if (in.gait == Gait::Ride) { const Vec3 fwd = Norm(Flat(hip.m.x)), mid = hip.pos - Vec3(0.f, 0.f, 46.f * k); out.push_back({mid - fwd * 90.f, mid + fwd * 60.f, 36.f}); }
}

void Drape::Start(const DrapeDef& d, const Vec3* edge, const Vec3& way)
{
	def = &d; const float link = d.length / static_cast<float>(d.links); p.clear();
	const Vec3 mid = Mix(edge[0], edge[d.chains - 1], 0.5f);
	for (int r = 0; r <= d.links; ++r)
	{
		const float t = static_cast<float>(r) / static_cast<float>(d.links);
		for (int c = 0; c < d.chains; ++c) { p.push_back(mid + (edge[c] - mid) * Lerp(1.f, d.wide, t) + way * (link * static_cast<float>(r))); }
	}
	old = p;
}
void Drape::Keep(Vec3& q, const std::vector<Bar>& bars, const Vec3& out, float floor) const
{
	for (const Bar& b : bars)
	{
		const Vec3 on = Nearest(b.a, b.b, q), d = q - on; const float r = b.r + def->off, l = Len(d); if (l >= r) { continue; }
		// What has come too deep leaves on the side it belongs to, and not through him.
		const float deep = Clamp01(1.f - l / r) * 1.6f; q = on + Norm(d + out * (deep * r), out) * r;
	}
	q.z = std::max(q.z, floor + 1.5f);
}
void Drape::Step(float dt, const Vec3* edge, const Vec3& wind, const Vec3& out, float floor, const std::vector<Bar>& bars)
{
	const DrapeDef& d = *def; const int n = d.chains, rows = d.links + 1; const float link = d.length / static_cast<float>(d.links);
	const auto at = [n](int r, int c) { return static_cast<size_t>(r * n + c); };
	// Cloth is stopped by the air. A tassel hardly is.
	const float drag = std::exp(-(1.2f + 2.6f * d.air) * dt);
	for (int r = 1; r < rows; ++r)
	{
		for (int c = 0; c < n; ++c)
		{
			Vec3& q = p[at(r, c)]; Vec3& was = old[at(r, c)]; const Vec3 v = (q - was) * drag; was = q;
			const float run = static_cast<float>(r) * link * 0.055f, side = static_cast<float>(c) * 0.5f;
			const float gust = 0.55f + 0.55f * std::sin(clock * 5.3f - run * 2.0f + side) + 0.35f * std::sin(clock * 9.1f - run * 3.3f - side);
			q += v + (Vec3(0.f, 0.f, -kFall) + wind * (gust * d.air) + out * (70.f * d.air / (1.f + run * run))) * (dt * dt);
		}
	}
	const auto pull = [&](size_t i, size_t j, float want, bool held, float stiff, bool push)
	{
		const Vec3 o = p[j] - p[i]; const float l = Len(o); if (l < 0.01f || (!push && l <= want)) { return; }
		const Vec3 m = o * ((l - want) / l * stiff); if (held) { p[j] -= m; } else { p[i] += m * 0.5f; p[j] -= m * 0.5f; }
	};
	const float top = n > 1 ? Dist(edge[0], edge[1]) : 0.f;
	for (int c = 0; c < n; ++c) { p[at(0, c)] = old[at(0, c)] = edge[c]; }
	for (int k = 0; k < 6; ++k)
	{
		for (int r = 1; r < rows; ++r)
		{
			const float wide = top * Lerp(1.f, d.wide, static_cast<float>(r) / static_cast<float>(d.links));
			for (int c = 0; c < n; ++c)
			{
				pull(at(r - 1, c), at(r, c), link, r == 1, 1.f, true);
				if (c > 0) { pull(at(r, c - 1), at(r, c), wide, false, 0.9f, n == 2 || Dist(p[at(r, c - 1)], p[at(r, c)]) > wide * 0.72f); const float cross = std::sqrt(link * link + wide * wide); pull(at(r - 1, c - 1), at(r, c), cross, r == 1, 0.5f, false); pull(at(r - 1, c), at(r, c - 1), cross, r == 1, 0.5f, false); }
				// It does not fold onto itself.
				if (r > 1) { const Vec3 o = p[at(r, c)] - p[at(r - 2, c)]; const float l = Len(o), least = link * 1.1f; if (l < least && l > 0.01f) { const Vec3 m = o * ((least - l) / l * 0.35f); p[at(r, c)] += m; if (r > 2) { p[at(r - 2, c)] -= m * 0.4f; } } }
			}
		}
		for (int r = 1; r < rows; ++r) { for (int c = 0; c < n; ++c) { Keep(p[at(r, c)], bars, out, floor); } }
	}
	// However fast he was: cloth does not stretch. What lags behind is drawn after its chain.
	const auto reel = [&](int r, int c, float slack) { Vec3& q = p[at(r, c)]; const Vec3 o = q - p[at(r - 1, c)]; const float l = Len(o), most = link * slack; if (l > most) { const Vec3 m = o * ((most - l) / l); q += m; old[at(r, c)] += m * 0.9f; } };
	for (int k = 0; k < 3; ++k) { for (int r = 1; r < rows; ++r) { for (int c = 0; c < n; ++c) { reel(r, c, 1.06f); Keep(p[at(r, c)], bars, out, floor); } } }
	for (int r = 1; r < rows; ++r) { for (int c = 0; c < n; ++c) { reel(r, c, 1.22f); } }
	// No point moves faster than cloth can.
	for (size_t i = static_cast<size_t>(n); i < p.size(); ++i) { const Vec3 v = p[i] - old[i]; const float l = Len(v), most = 1900.f * dt; if (l > most) { old[i] = p[i] - v * (most / l); } }
}

void Drape::Tick(float dt, const DrapeDef& d, const Animator& a, const PoseInput& in, const std::vector<Bar>& bars)
{
	const Frame3 f = a.World(d.on); Vec3 edge[kMostChains]; const int n = std::min(d.chains, kMostChains);
	for (int c = 0; c < n; ++c) { const float t = n > 1 ? static_cast<float>(c) / static_cast<float>(n - 1) : 0.5f; edge[c] = f.Apply((Mix(d.a, d.b, t) + d.bow * (1.f - (2.f * t - 1.f) * (2.f * t - 1.f))) * a.scale); }
	const Vec3 mid = Mix(d.a, d.b, 0.5f) + d.bow, out = Norm(f.m.Apply(Vec3(mid.x - (d.on == Joint::Pelvis ? 1.5f : 1.f), mid.y, 0.f)), f.m.x * -1.f);
	if (def != &d || p.size() != static_cast<size_t>(d.chains * (d.links + 1)) || Dist(p[0], edge[0]) > 240.f) { Start(d, edge, Norm(f.m.Apply(d.way))); clock = 1.7f * std::fabs(d.a.y) + static_cast<float>(d.links); }
	// A breath of wind is always there, and his own pace is most of it.
	const Vec3 breath{110.f * std::sin(clock * 0.9f) + 70.f, 110.f * std::cos(clock * 0.7f), 40.f * std::sin(clock * 1.7f)}, wind = (breath - in.vel * 1.15f) * 1.0f;
	dt = std::min(dt, 0.05f); const int steps = dt > 0.02f ? 3 : dt > 0.011f ? 2 : 1; const float h = dt / static_cast<float>(steps);
	Vec3 from[kMostChains]; for (int c = 0; c < n; ++c) { from[c] = p[static_cast<size_t>(c)]; }
	for (int s = 1; s <= steps; ++s) { clock += h; Vec3 now[kMostChains]; for (int c = 0; c < n; ++c) { now[c] = Mix(from[c], edge[c], static_cast<float>(s) / static_cast<float>(steps)); } Step(h, now, wind, out, in.pos.z, bars); }
}

void Drape::Mesh(MeshPart& out) const
{
	if (!def || p.empty()) { return; }
	const DrapeDef& d = *def; const int n = d.chains, rows = d.links + 1;
	const auto at = [&](int r, int c) -> const Vec3& { return p[static_cast<size_t>(std::clamp(r, 0, rows - 1) * n + std::clamp(c, 0, n - 1))]; };
	const auto place = [&](float r, float c)
	{
		const int i = std::clamp(static_cast<int>(r), 0, rows - 2), j = n > 1 ? std::clamp(static_cast<int>(c), 0, n - 2) : 0; const float f = r - static_cast<float>(i), g = c - static_cast<float>(j); Vec3 k[4];
		if (n == 2) { for (int q = 0; q < 2; ++q) { k[q] = Curve(at(i - 1, q), at(i, q), at(i + 1, q), at(i + 2, q), f); } return Mix(k[0], k[1], g); }
		if (n == 1) { return Curve(at(i - 1, 0), at(i, 0), at(i + 1, 0), at(i + 2, 0), f); }
		for (int q = 0; q < 4; ++q) { const int s = j - 1 + q; k[q] = Curve(at(i - 1, s), at(i, s), at(i + 1, s), at(i + 2, s), f); }
		return Curve(k[0], k[1], k[2], k[3], g);
	};
	const uint32_t base = static_cast<uint32_t>(out.pos.size());
	if (d.round > 0.f)
	{
		// A cord, a tassel or a tail of fur: round, and thickest in its lower half.
		const int fine = d.links * 2, sides = 8; Vec3 up{1.f, 0.f, 0.f}; float run = 0.f; Vec3 was = place(0.f, 0.5f);
		for (int i = 0; i <= fine; ++i)
		{
			const float t = static_cast<float>(i) / static_cast<float>(fine), r = t * static_cast<float>(d.links); const Vec3 c = place(r, 0.5f), go = Norm(place(std::min(r + 0.3f, static_cast<float>(d.links)), 0.5f) - place(std::max(r - 0.3f, 0.f), 0.5f), {0.f, 0.f, -1.f});
			up = Norm(up - go * Dot(up, go), Norm(Cross(go, Vec3(0.f, 1.f, 0.f)))); const Vec3 side = Cross(go, up); run += Dist(c, was); was = c;
			const float swell = d.point > 0.f ? (0.30f + 1.0f * std::pow(std::sin(kPi * std::pow(t, 0.85f) * 0.93f), 0.8f)) * (1.f - 0.85f * std::pow(t, 7.f)) : 1.f;
			for (int k = 0; k <= sides; ++k) { const float q = 2.f * kPi * static_cast<float>(k % sides) / static_cast<float>(sides), rag = 1.f + (d.torn > 0.f ? 0.10f * std::sin(static_cast<float>(k * 5 + i * 3)) : 0.f); const Vec3 o = up * std::cos(q) + side * std::sin(q); out.pos.push_back(c + o * (d.round * swell * rag)); out.nrm.push_back(o); out.uv.push_back({static_cast<float>(k) / static_cast<float>(sides), run / 20.f}); }
		}
		const uint32_t wide = static_cast<uint32_t>(sides) + 1;
		for (uint32_t i = 0; i < static_cast<uint32_t>(fine); ++i) { for (uint32_t k = 0; k + 1 < wide; ++k) { const uint32_t q = base + i * wide + k; for (const uint32_t v : {q, q + 1, q + wide, q + wide, q + 1, q + wide + 1}) { out.idx.push_back(v); } } }
		return;
	}
	const int cols = n == 2 ? 6 : (n - 1) * 2, fine = d.links * 2; float width = 0.f; for (int c = 1; c < n; ++c) { width += Dist(at(0, c), at(0, c - 1)); }
	std::vector<Vec3> q(static_cast<size_t>((fine + 1) * (cols + 1)));
	const auto id = [&](int i, int j) { return static_cast<size_t>(i * (cols + 1) + j); };
	for (int i = 0; i <= fine; ++i)
	{
		for (int j = 0; j <= cols; ++j)
		{
			const float h = static_cast<float>(j) / static_cast<float>(cols), side = std::fabs(2.f * h - 1.f), far = 1.f - (d.point >= 0.f ? d.point * side : -d.point * (1.f - side)) - (d.torn > 0.f ? d.torn / d.length * (0.5f + 0.5f * std::sin(static_cast<float>(j) * 2.7f + d.a.y)) : 0.f);
			const float t = static_cast<float>(i) / static_cast<float>(fine) * far; q[id(i, j)] = place(t * static_cast<float>(d.links), h * static_cast<float>(n - 1));
		}
	}
	const auto normal = [&](const std::vector<Vec3>& v, int i, int j) { return Norm(Cross(v[id(std::min(i + 1, fine), j)] - v[id(std::max(i - 1, 0), j)], v[id(i, std::min(j + 1, cols))] - v[id(i, std::max(j - 1, 0))]), {1.f, 0.f, 0.f}); };
	std::vector<Vec3> v = q;
	if (d.fold > 0.f) { for (int i = 0; i <= fine; ++i) { for (int j = 0; j <= cols; ++j) { const float h = static_cast<float>(j) / static_cast<float>(cols), t = static_cast<float>(i) / static_cast<float>(fine); v[id(i, j)] += normal(q, i, j) * (d.fold * (0.15f + 0.85f * t) * (std::sin((h * static_cast<float>(d.folds) + 0.1f * t) * 2.f * kPi + d.a.y) + 0.35f * std::sin(h * 11.f - t * 5.f))); } } }
	for (int i = 0; i <= fine; ++i)
	{
		for (int j = 0; j <= cols; ++j)
		{
			const float h = static_cast<float>(j) / static_cast<float>(cols), t = static_cast<float>(i) / static_cast<float>(fine);
			out.pos.push_back(v[id(i, j)]); out.nrm.push_back(normal(v, i, j)); out.uv.push_back({h * width / 20.f, t * d.length / 20.f});
		}
	}
	const uint32_t wide = static_cast<uint32_t>(cols) + 1;
	for (uint32_t i = 0; i < static_cast<uint32_t>(fine); ++i) { for (uint32_t k = 0; k + 1 < wide; ++k) { const uint32_t a = base + i * wide + k; for (const uint32_t w : {a, a + 1, a + wide, a + wide, a + 1, a + wide + 1}) { out.idx.push_back(w); } } }
}

void Wardcloth::Tick(float dt, const int8_t dress[kGearSlots], const int8_t fitting[kGearSlots], const Animator& a, const PoseInput& in)
{
	size_t n = 0; std::vector<Drape::Bar> bars;
	for (const DrapeDef& d : Drapes())
	{
		const int g = static_cast<int>(d.slot); if (dress[g] != static_cast<int8_t>(d.set) || fitting[g] < d.fitting) { continue; }
		if (bars.empty()) { Drape::Bars(a, in, bars); }
		// Each keeps its place in the list as long as he wears the same.
		if (n == hung.size()) { hung.emplace_back(); }
		hung[n].Tick(dt, d, a, in, bars); ++n;
	}
	hung.resize(n);
}
} // namespace ab

// --- What hangs from which set. Places are centimetres from the joint while he stands. -----------------------------------
namespace ab
{
const std::vector<DrapeDef>& Drapes()
{
	using S = ArmorSet; using G = GearSlot; using J = Joint;
	static const std::vector<DrapeDef> t = {
		// Benikura: the two long ends of the bow of cord on his back.
		{S::Benikura, G::Chest, 0, "beni_lace", J::Chest, {-17.4f, -1.8f, 22.f}, {-17.4f, -1.8f, 22.f}, {}, {-0.1f, -0.15f, -1.f}, 1, 8, 36.f, 1.f, 0.35f, 2.f, 0.f, 0, 0.6f, 0.95f, 0.f},
		{S::Benikura, G::Chest, 0, "beni_lace", J::Chest, {-17.4f, 1.8f, 22.f}, {-17.4f, 1.8f, 22.f}, {}, {-0.1f, 0.15f, -1.f}, 1, 8, 32.f, 1.f, 0.35f, 2.f, 0.f, 0, 0.6f, 0.95f, 0.f},
		// Sumikage: the two long torn ends of his scarf, those of the headband, and of the sash.
		{S::Sumikage, G::Chest, 0, "sumi_indigo", J::Chest, {-13.4f, -2.0f, 41.0f}, {-12.8f, 4.6f, 40.5f}, {}, {-0.70f, -0.12f, -0.70f}, 2, 13, 104.f, 1.9f, 1.35f, 2.4f, 0.8f, 1, 0.f, 0.f, 7.f},
		{S::Sumikage, G::Chest, 0, "sumi_indigo", J::Chest, {-13.2f, 2.0f, 40.0f}, {-12.2f, 8.0f, 39.0f}, {}, {-0.65f, 0.30f, -0.70f}, 2, 11, 78.f, 1.8f, 1.35f, 2.4f, 0.8f, 1, 0.f, 0.f, 6.f},
		{S::Sumikage, G::Head, 0, "sumi_indigo", J::Head, {-14.2f, -2.6f, 2.4f}, {-14.2f, -0.2f, 1.8f}, {}, {-0.75f, -0.20f, -0.65f}, 2, 7, 30.f, 1.3f, 1.3f, 1.4f, 0.2f, 1, 0.f, 0.f, 2.f},
		{S::Sumikage, G::Head, 0, "sumi_indigo", J::Head, {-14.2f, 0.2f, 1.8f}, {-14.2f, 2.6f, 2.4f}, {}, {-0.75f, 0.30f, -0.65f}, 2, 6, 24.f, 1.3f, 1.3f, 1.4f, 0.2f, 1, 0.f, 0.f, 2.f},
		{S::Sumikage, G::Chest, 0, "sumi_indigo", J::Pelvis, {-11.0f, -12.4f, -1.0f}, {-13.2f, -8.4f, -1.0f}, {}, {-0.2f, -0.1f, -1.f}, 2, 9, 54.f, 1.4f, 1.0f, 2.0f, 0.6f, 1, 0.f, 0.f, 3.f},
		{S::Sumikage, G::Chest, 0, "sumi_indigo", J::Pelvis, {-12.6f, -9.2f, -1.4f}, {-14.0f, -5.4f, -1.2f}, {}, {-0.2f, 0.1f, -1.f}, 2, 8, 42.f, 1.4f, 1.0f, 2.0f, 0.6f, 1, 0.f, 0.f, 3.f},
		// Tsukihara: the long white mane, and the skirts of the surcoat.
		{S::Tsukihara, G::Head, 0, "tsuki_mane", J::Head, {-17.5f, -9.5f, 1.0f}, {-17.5f, 9.5f, 1.0f}, {-4.0f, 0.f, 0.f}, {-0.35f, 0.f, -1.f}, 5, 8, 46.f, 0.85f, 0.7f, 6.5f, 1.5f, 4, 0.25f, 0.f, 7.f},
		{S::Tsukihara, G::Chest, 0, "tsuki_coat", J::Pelvis, {-6.6f, -16.4f, -2.4f}, {-6.6f, 16.4f, -2.4f}, {-7.0f, 0.f, 0.f}, {-0.25f, 0.f, -1.f}, 7, 8, 50.f, 1.35f, 0.9f, 8.0f, 1.6f, 3, 0.f, 0.f, 0.f},
		{S::Tsukihara, G::Chest, 0, "tsuki_coat", J::Pelvis, {17.4f, -14.2f, -2.4f}, {-6.6f, -16.4f, -2.4f}, {0.f, -4.4f, 0.f}, {0.05f, -0.15f, -1.f}, 4, 7, 43.f, 1.2f, 0.8f, 6.0f, 1.2f, 2, 0.f, 0.f, 0.f},
		{S::Tsukihara, G::Chest, 0, "tsuki_coat", J::Pelvis, {-6.6f, 16.4f, -2.4f}, {17.4f, 14.2f, -2.4f}, {0.f, 4.4f, 0.f}, {0.05f, 0.15f, -1.f}, 4, 7, 43.f, 1.2f, 0.8f, 6.0f, 1.2f, 2, 0.f, 0.f, 0.f},
		// Nagare: the skirts of a worn coat, and the cords of his hat.
		{S::Nagare, G::Chest, 0, "naga_haori", J::Pelvis, {-5.0f, -17.0f, -3.5f}, {-5.0f, 17.0f, -3.5f}, {-9.4f, 0.f, 0.f}, {-0.25f, 0.f, -1.f}, 7, 7, 40.f, 1.35f, 1.0f, 4.0f, 1.8f, 3, 0.f, 0.f, 6.f},
		{S::Nagare, G::Chest, 0, "naga_haori", J::Pelvis, {19.8f, -9.2f, -3.5f}, {-5.0f, -17.0f, -3.5f}, {0.f, -6.7f, 0.f}, {0.05f, -0.15f, -1.f}, 4, 7, 36.f, 1.3f, 1.0f, 4.0f, 1.4f, 2, 0.f, 0.f, 5.f},
		{S::Nagare, G::Chest, 0, "naga_haori", J::Pelvis, {-5.0f, 17.0f, -3.5f}, {19.8f, 9.2f, -3.5f}, {0.f, 6.7f, 0.f}, {0.05f, 0.15f, -1.f}, 4, 7, 38.f, 1.3f, 1.0f, 4.0f, 1.4f, 2, 0.f, 0.f, 8.f},
		// Zakuro: two long ends of the scarf, and the tails of the coat, cut like a swallow's.
		{S::Zakuro, G::Head, 0, "hair", J::Head, {-23.0f, -1.4f, 9.0f}, {-23.0f, -1.4f, 9.0f}, {}, {-0.35f, -0.10f, -0.9f}, 1, 7, 34.f, 1.f, 0.6f, 4.0f, 0.f, 0, 1.f, 2.6f, 0.5f},
		{S::Zakuro, G::Head, 0, "hair", J::Head, {-22.6f, 1.6f, 9.6f}, {-22.6f, 1.6f, 9.6f}, {}, {-0.35f, 0.14f, -0.9f}, 1, 6, 27.f, 1.f, 0.6f, 4.0f, 0.f, 0, 1.f, 2.3f, 0.5f},
		{S::Zakuro, G::Head, 0, "zaku_red", J::Head, {-11.8f, -2.2f, 7.4f}, {-11.8f, 0.2f, 7.0f}, {}, {-0.75f, -0.25f, -0.60f}, 2, 9, 46.f, 1.4f, 1.3f, 1.4f, 0.2f, 1, 0.f, 0.f, 2.f},
		{S::Zakuro, G::Chest, 0, "zaku_red", J::Chest, {-13.8f, 0.4f, 43.0f}, {-13.0f, 7.4f, 42.0f}, {}, {-0.85f, 0.15f, -0.55f}, 2, 14, 118.f, 2.1f, 1.45f, 2.6f, 1.0f, 1, -0.10f, 0.f, 5.f},
		{S::Zakuro, G::Chest, 0, "zaku_red", J::Chest, {-13.4f, 4.2f, 41.0f}, {-12.4f, 10.2f, 40.0f}, {}, {-0.80f, 0.40f, -0.60f}, 2, 12, 88.f, 2.1f, 1.45f, 2.6f, 1.0f, 1, -0.10f, 0.f, 5.f},
		{S::Zakuro, G::Chest, 0, "zaku_cloth", J::Pelvis, {-9.0f, -17.0f, -2.5f}, {-14.5f, -1.0f, -2.5f}, {-1.5f, -1.f, 0.f}, {-0.2f, -0.1f, -1.f}, 3, 8, 62.f, 0.75f, 0.9f, 4.0f, 0.8f, 1, 0.16f, 0.f, 0.f},
		{S::Zakuro, G::Chest, 0, "zaku_cloth", J::Pelvis, {-14.5f, 1.0f, -2.5f}, {-9.0f, 17.0f, -2.5f}, {-1.5f, 1.f, 0.f}, {-0.2f, 0.1f, -1.f}, 3, 8, 62.f, 0.75f, 0.9f, 4.0f, 0.8f, 1, 0.16f, 0.f, 0.f},
		// Onigara: the mane down his back, and the loose ends of the rope he wears for a belt.
		{S::Onigara, G::Head, 0, "oni_mane", J::Head, {-12.0f, -8.5f, 4.0f}, {-12.0f, 8.5f, 4.0f}, {-4.0f, 0.f, 0.f}, {-0.45f, 0.f, -1.f}, 5, 8, 52.f, 0.9f, 0.7f, 6.0f, 2.2f, 4, 0.30f, 0.f, 9.f},
		{S::Onigara, G::Chest, 0, "oni_cord", J::Pelvis, {18.6f, -3.2f, 1.5f}, {18.6f, -3.2f, 1.5f}, {}, {0.3f, -0.1f, -1.f}, 1, 7, 36.f, 1.f, 0.25f, 4.0f, 0.f, 0, 0.f, 1.5f, 0.f},
		{S::Onigara, G::Chest, 0, "oni_cord", J::Pelvis, {18.6f, 3.2f, 1.5f}, {18.6f, 3.2f, 1.5f}, {}, {0.3f, 0.1f, -1.f}, 1, 7, 30.f, 1.f, 0.25f, 4.0f, 0.f, 0, 0.f, 1.5f, 0.f},
		// Shirabi: the red ends of the cord that holds the mask, and one tail. At the last rank there are nine.
		{S::Shirabi, G::Head, 0, "shira_red", J::Head, {-12.4f, -1.9f, 9.0f}, {-12.4f, -0.3f, 8.8f}, {}, {-0.5f, -0.2f, -0.8f}, 2, 10, 50.f, 1.3f, 1.3f, 2.0f, 0.3f, 1, 0.f, 0.f, 0.f},
		{S::Shirabi, G::Head, 0, "shira_red", J::Head, {-12.4f, 0.3f, 8.8f}, {-12.4f, 1.9f, 9.0f}, {}, {-0.5f, 0.2f, -0.8f}, 2, 9, 42.f, 1.3f, 1.3f, 2.0f, 0.3f, 1, 0.f, 0.f, 0.f},
		{S::Shirabi, G::Chest, 0, "shira_fur", J::Pelvis, {-15.0f, 0.f, -1.5f}, {-15.0f, 0.f, -1.5f}, {}, {-0.75f, 0.f, -0.65f}, 1, 9, 74.f, 1.f, 0.55f, 9.0f, 0.f, 0, 1.f, 7.6f, 1.f},
		{S::Shirabi, G::Chest, 1, "shira_fur", J::Pelvis, {-14.2f, -4.5f, -1.5f}, {-14.2f, -4.5f, -1.5f}, {}, {-0.75f, -0.45f, -0.55f}, 1, 9, 68.f, 1.f, 0.55f, 8.5f, 0.f, 0, 1.f, 6.8f, 1.f},
		{S::Shirabi, G::Chest, 1, "shira_fur", J::Pelvis, {-14.2f, 4.5f, -1.5f}, {-14.2f, 4.5f, -1.5f}, {}, {-0.75f, 0.45f, -0.55f}, 1, 9, 68.f, 1.f, 0.55f, 8.5f, 0.f, 0, 1.f, 6.8f, 1.f},
		{S::Shirabi, G::Chest, 2, "shira_fur", J::Pelvis, {-13.2f, -8.0f, -1.0f}, {-13.2f, -8.0f, -1.0f}, {}, {-0.65f, -0.85f, -0.45f}, 1, 9, 62.f, 1.f, 0.55f, 8.0f, 0.f, 0, 1.f, 6.2f, 1.f},
		{S::Shirabi, G::Chest, 2, "shira_fur", J::Pelvis, {-13.2f, 8.0f, -1.0f}, {-13.2f, 8.0f, -1.0f}, {}, {-0.65f, 0.85f, -0.45f}, 1, 9, 62.f, 1.f, 0.55f, 8.0f, 0.f, 0, 1.f, 6.2f, 1.f},
		{S::Shirabi, G::Chest, 3, "shira_fur", J::Pelvis, {-14.6f, -2.5f, 1.5f}, {-14.6f, -2.5f, 1.5f}, {}, {-1.f, -0.20f, -0.10f}, 1, 9, 80.f, 1.f, 0.5f, 9.0f, 0.f, 0, 1.f, 6.8f, 1.f},
		{S::Shirabi, G::Chest, 3, "shira_fur", J::Pelvis, {-14.6f, 2.5f, 1.5f}, {-14.6f, 2.5f, 1.5f}, {}, {-1.f, 0.20f, -0.10f}, 1, 9, 80.f, 1.f, 0.5f, 9.0f, 0.f, 0, 1.f, 6.8f, 1.f},
		{S::Shirabi, G::Chest, 3, "shira_fur", J::Pelvis, {-13.4f, -6.5f, 1.5f}, {-13.4f, -6.5f, 1.5f}, {}, {-0.9f, -0.70f, -0.10f}, 1, 9, 72.f, 1.f, 0.5f, 9.0f, 0.f, 0, 1.f, 6.2f, 1.f},
		{S::Shirabi, G::Chest, 3, "shira_fur", J::Pelvis, {-13.4f, 6.5f, 1.5f}, {-13.4f, 6.5f, 1.5f}, {}, {-0.9f, 0.70f, -0.10f}, 1, 9, 72.f, 1.f, 0.5f, 9.0f, 0.f, 0, 1.f, 6.2f, 1.f},
		// Hachisu: the skirts of his robe, and the end of the cowl.
		{S::Hachisu, G::Chest, 0, "hachi_robe", J::Pelvis, {-6.4f, -15.6f, -2.2f}, {-6.4f, 15.6f, -2.2f}, {-6.2f, 0.f, 0.f}, {-0.2f, 0.f, -1.f}, 7, 7, 38.f, 1.35f, 0.7f, 6.0f, 1.8f, 4, 0.f, 0.f, 0.f},
		{S::Hachisu, G::Chest, 0, "hachi_robe", J::Pelvis, {17.0f, -12.6f, -2.2f}, {-6.4f, -15.6f, -2.2f}, {0.f, -4.5f, 0.f}, {0.f, -0.15f, -1.f}, 4, 7, 36.f, 1.3f, 0.7f, 6.0f, 1.4f, 2, 0.f, 0.f, 0.f},
		{S::Hachisu, G::Chest, 0, "hachi_robe", J::Pelvis, {-6.4f, 15.6f, -2.2f}, {17.0f, 12.6f, -2.2f}, {0.f, 4.5f, 0.f}, {0.f, 0.15f, -1.f}, 4, 7, 36.f, 1.3f, 0.7f, 6.0f, 1.4f, 2, 0.f, 0.f, 0.f},
	};
	return t;
}
bool TucksScarf(ArmorSet s) { return OldSchool(s) && s != ArmorSet::Nagare; }
} // namespace ab
