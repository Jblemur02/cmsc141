#include "ab/Side.h"
#include "ab/Arsenal.h"

namespace ab
{
namespace
{
void Merge(std::vector<Vec2>& r)
{
	std::sort(r.begin(), r.end(), [](const Vec2& a, const Vec2& b) { return a.x < b.x; });
	size_t n = 0;
	for (const Vec2& q : r) { if (n > 0 && q.x <= r[n - 1].y + 0.05f) { r[n - 1].y = std::max(r[n - 1].y, q.y); } else { r[n++] = q; } }
	r.resize(n);
}
/** The runs at `x`, each `more` wider on both sides, from every column within `more` as well. */
std::vector<Vec2> Thick(const SideView& s, float x, float more)
{
	std::vector<Vec2> r;
	const int a = static_cast<int>(std::ceil((x - more - s.from) / s.step)), b = static_cast<int>(std::floor((x + more - s.from) / s.step));
	for (int i = std::max(a, 0); i <= b && i < static_cast<int>(s.runs.size()); ++i)
	{
		const float d = s.from + s.step * static_cast<float>(i) - x, up = std::sqrt(std::max(0.f, more * more - d * d));
		for (const Vec2& q : s.runs[static_cast<size_t>(i)]) { r.push_back({q.x - up, q.y + up}); }
	}
	Merge(r);
	return r;
}
/** One stretch between two columns: soft above and below, sharp where the next one joins it, so that no seams show. `out` points up across the weapon. */
void Stretch(Canvas::Cmd& m, const Vec2 (&p)[4], const Vec2& out, const Ink& c)
{
	const uint32_t b = static_cast<uint32_t>(m.v.size());
	const Ink none = c.Dim(0.f);
	for (int i = 0; i < 4; ++i)
	{
		// Corners 0 and 1 lie below, 2 and 3 above.
		const float s = i < 2 ? -1.f : 1.f;
		m.v.push_back({p[i].x - out.x * s * 0.35f, p[i].y - out.y * s * 0.35f, c});
		m.v.push_back({p[i].x + out.x * s * 0.75f, p[i].y + out.y * s * 0.75f, none});
	}
	for (const uint32_t k : {0u, 2u, 4u, 0u, 4u, 6u, 0u, 1u, 3u, 0u, 3u, 2u, 4u, 5u, 7u, 4u, 7u, 6u}) { m.i.push_back(b + k); }
}
} // namespace

SideView SideOf(const KitMesh& m, float step)
{
	SideView s;
	Vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
	for (const MeshPart& p : m.parts) { for (const uint32_t i : p.idx) { const Vec3& v = p.pos[i]; lo = {std::min(lo.x, v.x), std::min(lo.y, v.y)}; hi = {std::max(hi.x, v.x), std::max(hi.y, v.y)}; } }
	if (lo.x > hi.x) { return s; }
	s.lo = lo; s.hi = hi;
	const float wide = std::max(hi.x - lo.x, 1.f);
	s.step = step > 0.f ? step : wide / 120.f; s.from = lo.x + s.step * 0.5f;
	s.runs.resize(static_cast<size_t>(std::max(1, static_cast<int>(wide / s.step))));
	for (const MeshPart& p : m.parts)
	{
		for (size_t t = 0; t + 2 < p.idx.size(); t += 3)
		{
			const Vec3* v[3] = {&p.pos[p.idx[t]], &p.pos[p.idx[t + 1]], &p.pos[p.idx[t + 2]]};
			const float x0 = std::min({v[0]->x, v[1]->x, v[2]->x}), x1 = std::max({v[0]->x, v[1]->x, v[2]->x});
			for (int i = std::max(0, static_cast<int>(std::ceil((x0 - s.from) / s.step))); i < static_cast<int>(s.runs.size()); ++i)
			{
				const float x = s.from + s.step * static_cast<float>(i);
				if (x > x1) { break; }
				float a = 1e9f, b = -1e9f;
				for (int k = 0; k < 3; ++k)
				{
					const Vec3 &q = *v[k], &r = *v[(k + 1) % 3];
					if ((q.x > x) == (r.x > x) || std::fabs(r.x - q.x) < 1e-6f) { continue; }
					const float y = Lerp(q.y, r.y, (x - q.x) / (r.x - q.x));
					a = std::min(a, y); b = std::max(b, y);
				}
				if (a <= b) { s.runs[static_cast<size_t>(i)].push_back({a, b}); }
			}
		}
	}
	for (std::vector<Vec2>& r : s.runs) { Merge(r); }
	return s;
}
const SideView& SideOf(Weapon w)
{
	static std::vector<SideView> all(static_cast<size_t>(kWeapons));
	static std::vector<bool> made(static_cast<size_t>(kWeapons), false);
	const size_t i = w < Weapon::Count ? static_cast<size_t>(w) : 0;
	if (!made[i]) { all[i] = SideOf(GetGear(static_cast<Gear>(i))); made[i] = true; }
	return all[i];
}
float Unlike(const SideView& a, const SideView& b)
{
	const float lo = std::min(a.lo.x, b.lo.x) - 3.f, hi = std::max(a.hi.x, b.hi.x) + 3.f, more = std::min(1.6f, 0.02f * (hi - lo));
	float both = 0.f, any = 0.f;
	for (float x = lo; x < hi; x += 0.8f)
	{
		std::vector<Vec2> p = Thick(a, x, more), q = Thick(b, x, more);
		for (const Vec2& i : p) { any += i.y - i.x; for (const Vec2& k : q) { both += std::max(0.f, std::min(i.y, k.y) - std::max(i.x, k.x)); } }
		for (const Vec2& k : q) { any += k.y - k.x; }
	}
	any -= both;
	return any > 0.f ? 1.f - both / any : 0.f;
}
void DrawArm(Canvas& c, Weapon w, float x, float y, float wide, float high, const Ink& ink)
{
	if (w >= Weapon::Count) { return; }
	const SideView& s = SideOf(w);
	// What is taller than long lies down, as bows do on a rack.
	const float along = s.hi.x - s.lo.x, across = s.hi.y - s.lo.y;
	const bool turn = across > along * 1.25f, pair = GetWeapon(w).hands == 3;
	// Two of a kind lie one behind the other, and round ones side by side.
	const bool abreast = pair && !turn && along < across * 2.2f;
	const float len = (turn ? across : along) * (abreast ? 1.75f : 1.f), tall = (turn ? along : across) * (pair && !abreast ? 1.7f : 1.f), k = std::min(wide / std::max(len, 1.f), high / std::max(tall, 1.f));
	const float cx = x + wide * 0.5f, cy = y + high * 0.5f;
	// Nothing may vanish in a small picture.
	const float least = 1.1f;
	Canvas::Cmd m;
	for (int n = pair ? 1 : 0; n >= 0; --n)
	{
		const float flip = n ? -1.f : 1.f, off = pair ? (n ? 0.21f : -0.21f) * (abreast ? len : tall) * k : 0.f;
		const Ink shade = n ? ink.Dim(0.55f) : ink;
		const auto At = [&](float px, float py) { const float u = (px - (s.lo.x + s.hi.x) * 0.5f) * k, v = (py - (s.lo.y + s.hi.y) * 0.5f) * k; return turn ? Vec2{cx + v, cy - u} : abreast ? Vec2{cx + off * -1.f + u, cy + v * flip} : Vec2{cx + u, cy + off + v * flip}; };
		for (size_t i = 0; i + 1 < s.runs.size(); ++i)
		{
			const float x0 = s.from + s.step * static_cast<float>(i), x1 = x0 + s.step;
			for (const Vec2& a : s.runs[i])
			{
				for (const Vec2& b : s.runs[i + 1])
				{
					if (a.x > b.y || b.x > a.y) { continue; }
					const float fat0 = std::max(0.f, least / k - (a.y - a.x)) * 0.5f, fat1 = std::max(0.f, least / k - (b.y - b.x)) * 0.5f;
					const Vec2 p[4] = {At(x0, a.x - fat0), At(x1, b.x - fat1), At(x1, b.y + fat1), At(x0, a.y + fat0)};
					Stretch(m, p, turn ? Vec2{1.f, 0.f} : Vec2{0.f, flip}, shade);
				}
			}
		}
	}
	if (!m.i.empty()) { c.cmds.push_back(std::move(m)); }
}
} // namespace ab
