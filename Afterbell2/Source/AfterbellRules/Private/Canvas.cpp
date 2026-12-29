#include "ab/Canvas.h"

namespace ab
{
Canvas::Cmd& Canvas::Mesh()
{
	if (cmds.empty() || cmds.back().kind != Kind::Mesh || cmds.back().v.size() > 30000) { cmds.emplace_back(); }
	return cmds.back();
}
void Canvas::Poly(const std::vector<Vec2>& p, const Ink& c)
{
	const size_t n = p.size();
	if (n < 3 || c.a <= 0.f) { return; }
	Cmd& m = Mesh();
	const uint32_t base = static_cast<uint32_t>(m.v.size());
	Vec2 mid;
	for (const Vec2& q : p) { mid.x += q.x / static_cast<float>(n); mid.y += q.y / static_cast<float>(n); }
	const Ink out = c.Dim(0.f);
	for (const Vec2& q : p)
	{
		const float dx = q.x - mid.x, dy = q.y - mid.y, l = std::max(std::sqrt(dx * dx + dy * dy), 0.01f);
		m.v.push_back({q.x - dx / l * 0.4f, q.y - dy / l * 0.4f, c});
		m.v.push_back({q.x + dx / l * 0.8f, q.y + dy / l * 0.8f, out});
	}
	for (uint32_t i = 1; i + 1 < n; ++i) { for (const uint32_t k : {0u, i, i + 1}) { m.i.push_back(base + k * 2); } }
	for (uint32_t i = 0; i < n; ++i)
	{
		const uint32_t a = base + i * 2, b = base + static_cast<uint32_t>((i + 1) % n) * 2;
		for (const uint32_t k : {a, a + 1, b, b, a + 1, b + 1}) { m.i.push_back(k); }
	}
}
void Canvas::Fade(float x, float y, float w, float h, const Ink& from, const Ink& to, bool sideways)
{
	Cmd& m = Mesh();
	const uint32_t b = static_cast<uint32_t>(m.v.size());
	m.v.push_back({x, y, from}); m.v.push_back({x + w, y, sideways ? to : from}); m.v.push_back({x + w, y + h, to}); m.v.push_back({x, y + h, sideways ? from : to});
	for (const uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) { m.i.push_back(b + k); }
}
void Canvas::Box(float x, float y, float w, float h, const Ink& c) { if (c.a > 0.f && w > 0.f && h > 0.f) { Fade(x, y, w, h, c, c); } }
void Canvas::Frame(float x, float y, float w, float h, float t, const Ink& c) { Box(x, y, w, t, c); Box(x, y + h - t, w, t, c); Box(x, y + t, t, h - 2.f * t, c); Box(x + w - t, y + t, t, h - 2.f * t, c); }
void Canvas::Line(float x0, float y0, float x1, float y1, float t, const Ink& c)
{
	const float dx = x1 - x0, dy = y1 - y0, l = std::sqrt(dx * dx + dy * dy);
	if (l < 0.01f || c.a <= 0.f) { return; }
	const float nx = -dy / l, ny = dx / l, a = t * 0.5f, b = a + 0.9f;
	Cmd& m = Mesh();
	const uint32_t s = static_cast<uint32_t>(m.v.size());
	const Ink o = c.Dim(0.f);
	const float off[4] = {-b, -a, a, b};
	for (int i = 0; i < 4; ++i) { const Ink& k = i == 0 || i == 3 ? o : c; m.v.push_back({x0 + nx * off[i], y0 + ny * off[i], k}); m.v.push_back({x1 + nx * off[i], y1 + ny * off[i], k}); }
	for (uint32_t i = 0; i < 3; ++i) { const uint32_t q = s + i * 2; for (const uint32_t k : {q, q + 1, q + 2, q + 2, q + 1, q + 3}) { m.i.push_back(k); } }
}
void Canvas::Disc(float x, float y, float r, const Ink& c, int sides, float turn)
{
	const int n = sides > 0 ? sides : std::clamp(static_cast<int>(r * 0.9f) + 8, 10, 48);
	std::vector<Vec2> p;
	for (int i = 0; i < n; ++i) { const float a = (turn + 360.f * static_cast<float>(i) / static_cast<float>(n)) * kDeg; p.push_back({x + std::sin(a) * r, y - std::cos(a) * r}); }
	Poly(p, c);
}
void Canvas::Ring(float x, float y, float r, float t, const Ink& c, float from, float span, int sides)
{
	const int n = sides > 0 ? sides : std::clamp(static_cast<int>(r * std::fabs(span) / 360.f) + 6, 8, 64);
	const auto at = [&](int i) { const float a = (from + span * static_cast<float>(i) / static_cast<float>(n)) * kDeg; return Vec2{x + std::sin(a) * r, y - std::cos(a) * r}; };
	for (int i = 0; i < n; ++i) { const Vec2 a = at(i), b = at(i + 1); Line(a.x, a.y, b.x, b.y, t, c); }
}
void Canvas::Map(float x, float y, float w, float h, float u0, float v0, float u1, float v1, const Ink& c)
{
	cmds.emplace_back();
	Cmd& m = cmds.back();
	m.kind = Kind::Map; m.x = x; m.y = y; m.w = w; m.h = h; m.u0 = u0; m.v0 = v0; m.u1 = u1; m.v1 = v1; m.ink = c;
}
float Canvas::Measure(std::string_view s, float size, Face f) const { return ruler ? ruler->Width(s, size * textScale, f) : static_cast<float>(s.size()) * size * textScale * 0.47f; }
float Canvas::Text(float x, float y, float size, std::string_view s, const Ink& c, Align a, Face f, bool shadow)
{
	if (s.empty() || c.a <= 0.f) { return 0.f; }
	if (shadow) { Text(x + 1.5f, y + 1.5f, size, s, {0.f, 0.f, 0.f, 0.75f * c.a}, a, f); }
	cmds.emplace_back();
	Cmd& m = cmds.back();
	m.kind = Kind::Text; m.x = x; m.y = y; m.size = size * textScale; m.text = std::string(s); m.ink = c; m.align = a; m.face = f;
	m.w = Measure(s, size, f);
	return m.w;
}
std::vector<std::string> Canvas::Wrap(std::string_view s, float w, float size, Face f) const
{
	std::vector<std::string> out;
	std::string line;
	const auto word = [&](std::string_view q)
	{
		const std::string next = line.empty() ? std::string(q) : line + " " + std::string(q);
		if (!line.empty() && Measure(next, size, f) > w) { out.push_back(line); line = std::string(q); }
		else { line = next; }
	};
	size_t i = 0;
	while (i <= s.size())
	{
		size_t e = i;
		while (e < s.size() && s[e] != ' ' && s[e] != '\n') { ++e; }
		if (e > i) { word(s.substr(i, e - i)); }
		if (e < s.size() && s[e] == '\n') { out.push_back(line); line.clear(); }
		i = e + 1;
	}
	if (!line.empty()) { out.push_back(line); }
	return out;
}
float Canvas::Para(float x, float y, float w, float size, std::string_view s, const Ink& c, Face f, Align a, bool shadow)
{
	const float step = size * textScale * 1.32f;
	float at = y;
	for (const std::string& l : Wrap(s, w, size, f)) { Text(a == Align::Centre ? x + w * 0.5f : (a == Align::Right ? x + w : x), at, size, l, c, a, f, shadow); at += step; }
	return at - y;
}
} // namespace ab
