// The sculpted bodies as the tests read them: whole files, and where the skin lies in a pose.
#pragma once
#include "ab/Figure.h"
#include "check.h"
#include <array>
#include <cstring>
#include <string>
#include <vector>

namespace skin
{
using namespace ab;

struct Sheet { std::string mat; std::vector<Vec3> pos; std::vector<uint8_t> which, much; std::vector<uint32_t> idx; };
struct Skin
{
	std::vector<Frame3> bind;
	std::vector<std::vector<Sheet>> lods;
	size_t bytes = 0;
	bool good = false;
};
/** Reads a body with the same rules as the editor's reader. */
inline Skin Read(const std::string& id)
{
	Skin s; const std::string d = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Import/People/" + id + ".abm");
	size_t at = 4; bool ok = d.size() > 12 && d.compare(0, 4, "ABM1") == 0; s.bytes = d.size();
	const auto Take = [&](void* to, size_t n) { if (!ok || at + n > d.size()) { ok = false; return; } if (n) { std::memcpy(to, d.data() + at, n); } at += n; };
	const auto One = [&] { uint32_t v = 0; Take(&v, 4); return v; };
	const uint32_t bones = One(), lods = One();
	if (!ok || bones > 64 || lods > 6) { return s; }
	for (uint32_t i = 0; i < bones; ++i) { float f[12] = {}; Take(f, sizeof f); s.bind.push_back({{{f[3], f[4], f[5]}, {f[6], f[7], f[8]}, {f[9], f[10], f[11]}}, {f[0], f[1], f[2]}}); }
	for (uint32_t l = 0; l < lods && ok; ++l)
	{
		s.lods.emplace_back();
		const uint32_t n = One();
		for (uint32_t k = 0; k < n && ok; ++k)
		{
			Sheet q; const uint32_t letters = One(); if (letters > 64) { ok = false; break; }
			q.mat.resize(letters); Take(q.mat.data(), letters);
			const uint32_t points = One(), corners = One(); if (points > 1000000 || corners > 6000000) { ok = false; break; }
			q.pos.resize(points); Take(q.pos.data(), points * 12); at += points * (12 + 8 + 1);
			q.which.resize(points * 4); Take(q.which.data(), points * 4); q.much.resize(points * 4); Take(q.much.data(), points * 4);
			q.idx.resize(corners); Take(q.idx.data(), corners * 4);
			s.lods.back().push_back(std::move(q));
		}
	}
	s.good = ok && at == d.size() && !s.lods.empty();
	return s;
}
inline size_t Triangles(const std::vector<Sheet>& l) { size_t n = 0; for (const Sheet& q : l) { n += q.idx.size() / 3; } return n; }
using Pose = std::array<Frame3, kGiantBones>;
inline Pose Bind(const Skin& s) { Pose p; p.fill(s.bind[static_cast<size_t>(Joint::Chest)]); for (size_t i = 0; i < s.bind.size(); ++i) { p[static_cast<size_t>(GiantBone(static_cast<int>(i)))] = s.bind[i]; } HalfBones(p); return p; }
/** Where the skin lies, the way the engine works it out. In the size of the file. */
inline std::vector<Vec3> Wear(const Sheet& q, const Pose& bind, const Pose& now)
{
	std::vector<Vec3> out(q.pos.size());
	for (size_t i = 0; i < q.pos.size(); ++i) { for (size_t k = 0; k < 4; ++k) { const uint8_t w = q.much[i * 4 + k]; if (w) { const size_t b = q.which[i * 4 + k]; out[i] += now[b].Apply(bind[b].Inv(q.pos[i])) * (static_cast<float>(w) / 255.f); } } }
	return out;
}
/** The outline of a sculpted guardian in the pose of `a`: points of its simplest level, in centimetres of the game. Empty when there is no such body. */
inline std::vector<Vec3> Points(const Animator& a)
{
	std::vector<Vec3> out; const FigureDef& d = GetFigure(a.Who()); const Skin s = Read(d.id);
	if (!s.good || !d.giant) { return out; }
	const Pose bind = Bind(s); Pose now; a.Bones(now); for (Frame3& f : now) { f.pos = f.pos * (1.f / d.scale); }
	for (const Sheet& q : s.lods.back()) { for (const Vec3& v : Wear(q, bind, now)) { out.push_back(v * d.scale); } }
	return out;
}
}
