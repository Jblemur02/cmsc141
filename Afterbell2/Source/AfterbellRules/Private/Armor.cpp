// Bodies as data: reading, writing, and where Ren's own clothes give way to what he wears.
#include "ab/Armor.h"
#include "ab/Drape.h"
#include "Tailor.h"
#include <algorithm>
#include <cstring>

namespace ab
{
namespace
{
const char* kUnder[static_cast<int>(Under::Count)] = {"face", "hair", "top", "sash", "fore", "wrist", "hand", "legs", "boot", "scarf"};

int Main(const Pull& p) { int best = 0; for (int k = 1; k < 4; ++k) { if (p.much[static_cast<size_t>(k)] > p.much[static_cast<size_t>(best)]) { best = k; } } return p.which[static_cast<size_t>(best)]; }
std::string Tail(const std::string& sheet) { const size_t at = sheet.find('@'); return at == std::string::npos ? std::string() : sheet.substr(at + 1); }

Under PlaceOf(const std::string& cloth, const Vec3& at, int bone)
{
	if (cloth == "hair") { return Under::Hair; }
	if (cloth == "teal") { return Under::Scarf; }
	if (cloth == "hakama") { return Under::Legs; }
	if (cloth == "ivory" || cloth == "inkmark" || cloth == "rib") { return Under::Top; }
	if (cloth == "brown") { return Under::Sash; }
	if (cloth == "leather" || cloth == "rubber" || at.z < 40.f) { return Under::Boot; }
	const bool arm = std::fabs(at.y) > 27.f && at.z < 127.f;
	if (cloth == "Skin_Ren") { return !arm ? Under::Face : bone == 5 || bone == 8 || bone == 21 || bone == 22 ? Under::Hand : Under::Fore; }
	if (cloth.compare(0, 4, "Eye_") == 0) { return Under::Face; }
	if (arm) { return Under::Wrist; }
	return cloth == "ink" && at.z < 110.3f && bone != 1 ? Under::Sash : Under::Top;
}
/** Gives every level of detail the same sheets in the same order, because the engine counts surfaces by their place. Where a level has nothing for a sheet, it gets a speck inside him. */
void Align(SkinBody& b)
{
	std::vector<std::string> names;
	for (const std::vector<SkinSheet>& lod : b.lods) { for (const SkinSheet& s : lod) { if (std::find(names.begin(), names.end(), s.name) == names.end()) { names.push_back(s.name); } } }
	for (std::vector<SkinSheet>& lod : b.lods)
	{
		std::vector<SkinSheet> now;
		for (const std::string& n : names)
		{
			const auto at = std::find_if(lod.begin(), lod.end(), [&n](const SkinSheet& s) { return s.name == n && !s.idx.empty(); });
			if (at != lod.end()) { now.push_back(std::move(*at)); continue; }
			SkinSheet speck; speck.name = n; Pull hip; hip.much[0] = 255;
			for (const Vec3& p : {Vec3(0.f, 0.f, 104.f), Vec3(0.1f, 0.f, 104.f), Vec3(0.f, 0.1f, 104.f)}) { speck.pos.push_back(p); speck.nrm.push_back({0.f, 0.f, 1.f}); speck.uv.push_back({p.x, p.y}); speck.shade.push_back(128); speck.pull.push_back(hip); }
			speck.idx = {0, 1, 2}; now.push_back(std::move(speck));
		}
		lod = std::move(now);
	}
}
} // namespace

std::string SurfaceOf(const std::string& sheet) { return sheet.substr(0, sheet.find('@')); }
bool ScarfShows(const int8_t dress[kGearSlots]) { const int8_t c = dress[static_cast<int>(GearSlot::Chest)]; return c < 0 || !TucksScarf(static_cast<ArmorSet>(c)); }
bool RenShows(const std::string& sheet, const int8_t dress[kGearSlots])
{
	const std::string tail = Tail(sheet);
	const auto worn = [dress](GearSlot g) { return dress[static_cast<int>(g)] >= 0; };
	const auto is = [&tail](Under u) { return tail == kUnder[static_cast<int>(u)]; };
	if (is(Under::Hair)) { return !worn(GearSlot::Head); }
	if (is(Under::Top) || is(Under::Sash)) { return !worn(GearSlot::Chest); }
	if (is(Under::Fore) || is(Under::Wrist)) { return !worn(GearSlot::Bracers); }
	if (is(Under::Legs) || is(Under::Boot)) { return !worn(GearSlot::Boots); }
	if (is(Under::Scarf)) { return ScarfShows(dress); }
	return true;
}
bool ArmorShows(const std::string& sheet, int fitting) { const std::string tail = Tail(sheet); return tail.empty() || tail[0] - '0' <= fitting; }
std::string ArmorName(ArmorSet s, GearSlot g)
{
	static const char* sets[kSets] = {"NightHeron", "Mossweave", "ReefGuard", "Kilnplate", "Snowmantle", "HighSilk", "Riverglass", "Dunehide", "FaultIron", "Thorncoat", "PrismMail", "CrossingRobes", "Benikura", "Tsukihara", "Nagare", "Sumikage", "Zakuro", "Onigara", "Shirabi", "Hachisu"};
	return std::string("Armor_") + sets[static_cast<int>(s)] + "_" + SlotName(g);
}

bool ReadBody(const uint8_t* data, size_t size, SkinBody& out)
{
	out = {};
	size_t at = 4; bool ok = size > 12 && std::memcmp(data, "ABM1", 4) == 0;
	const auto take = [&](void* to, size_t n) { if (!ok || n > size - at) { ok = false; return; } if (n) { std::memcpy(to, data + at, n); } at += n; };
	const auto one = [&] { uint32_t v = 0; take(&v, 4); return v; };
	const uint32_t bones = one(), lods = one();
	if (!ok || bones > 64 || lods > 6) { return false; }
	for (uint32_t i = 0; i < bones; ++i) { float f[12] = {}; take(f, sizeof f); out.bind.push_back({{{f[3], f[4], f[5]}, {f[6], f[7], f[8]}, {f[9], f[10], f[11]}}, {f[0], f[1], f[2]}}); }
	for (uint32_t l = 0; l < lods && ok; ++l)
	{
		out.lods.emplace_back();
		const uint32_t n = one();
		for (uint32_t k = 0; k < n && ok; ++k)
		{
			SkinSheet s; const uint32_t letters = one(); if (letters > 64) { return false; }
			s.name.resize(letters); take(s.name.data(), letters);
			const uint32_t points = one(), corners = one(); if (points > 1000000 || corners > 6000000) { return false; }
			s.pos.resize(points); s.nrm.resize(points); s.uv.resize(points); s.shade.resize(points); s.pull.resize(points); s.idx.resize(corners);
			static_assert(sizeof(Vec3) == 12 && sizeof(Vec2) == 8);
			take(s.pos.data(), points * 12); take(s.nrm.data(), points * 12); take(s.uv.data(), points * 8); take(s.shade.data(), points);
			for (Pull& p : s.pull) { take(p.which.data(), 4); }
			for (Pull& p : s.pull) { take(p.much.data(), 4); }
			take(s.idx.data(), corners * 4);
			for (const uint32_t i : s.idx) { ok = ok && i < points; }
			out.lods.back().push_back(std::move(s));
		}
	}
	return ok && at == size && !out.lods.empty();
}
std::vector<uint8_t> WriteBody(const SkinBody& b)
{
	std::vector<uint8_t> out;
	const auto put = [&out](const void* from, size_t n) { const uint8_t* p = static_cast<const uint8_t*>(from); out.insert(out.end(), p, p + n); };
	const auto one = [&put](size_t v) { const uint32_t w = static_cast<uint32_t>(v); put(&w, 4); };
	put("ABM1", 4); one(b.bind.size()); one(b.lods.size());
	for (const Frame3& f : b.bind) { for (const Vec3& v : {f.pos, f.m.x, f.m.y, f.m.z}) { put(&v, 12); } }
	for (const std::vector<SkinSheet>& l : b.lods)
	{
		one(l.size());
		for (const SkinSheet& s : l)
		{
			one(s.name.size()); put(s.name.data(), s.name.size()); one(s.pos.size()); one(s.idx.size());
			put(s.pos.data(), s.pos.size() * 12); put(s.nrm.data(), s.nrm.size() * 12); put(s.uv.data(), s.uv.size() * 8); put(s.shade.data(), s.shade.size());
			for (const Pull& p : s.pull) { put(p.which.data(), 4); }
			for (const Pull& p : s.pull) { put(p.much.data(), 4); }
			put(s.idx.data(), s.idx.size() * 4);
		}
	}
	return out;
}

void CutRen(SkinBody& ren)
{
	for (std::vector<SkinSheet>& lod : ren.lods)
	{
		std::vector<SkinSheet> cut;
		for (const SkinSheet& s : lod)
		{
			if (s.name.find('@') != std::string::npos) { return; }
			std::array<int, static_cast<size_t>(Under::Count)> sheet; sheet.fill(-1);
			std::array<std::vector<uint32_t>, static_cast<size_t>(Under::Count)> now;
			for (size_t i = 0; i + 2 < s.idx.size(); i += 3)
			{
				const Vec3 mid = (s.pos[s.idx[i]] + s.pos[s.idx[i + 1]] + s.pos[s.idx[i + 2]]) * (1.f / 3.f);
				const size_t to = static_cast<size_t>(PlaceOf(s.name, mid, Main(s.pull[s.idx[i]])));
				if (sheet[to] < 0) { sheet[to] = static_cast<int>(cut.size()); cut.emplace_back(); cut.back().name = s.name + "@" + kUnder[to]; now[to].assign(s.pos.size(), ~0u); }
				SkinSheet& q = cut[static_cast<size_t>(sheet[to])];
				for (size_t k = 0; k < 3; ++k)
				{
					const uint32_t from = s.idx[i + k]; uint32_t& at = now[to][from];
					if (at == ~0u) { at = static_cast<uint32_t>(q.pos.size()); q.pos.push_back(s.pos[from]); q.nrm.push_back(s.nrm[from]); q.uv.push_back(s.uv[from]); q.shade.push_back(s.shade[from]); q.pull.push_back(s.pull[from]); }
					q.idx.push_back(at);
				}
			}
		}
		lod = std::move(cut);
	}
	// The loose ends of his belt used to hang free in front of him, tied to the hips, and every step went through them. They lie on the cloth now and go with the leg under it.
	const Measures m(ren);
	constexpr float kLow = 60.f, kStep = 3.f; std::array<float, 14> cloth{}, belt{}; belt.fill(99.f);
	const auto band = [](float z) { return static_cast<size_t>(std::clamp(static_cast<int>((z - kLow) / kStep), 0, 13)); };
	for (size_t i = 0; i < m.pos.size(); ++i) { const Vec3& p = m.pos[i]; if ((m.over[i] & OverLegs) && p.y > -10.f && p.y < 0.f && p.z > kLow && p.z < 102.f) { float& x = cloth[band(p.z)]; x = std::max(x, p.x); } }
	for (const SkinSheet& s : ren.lods[0]) { if (s.name == "brown@sash") { for (const Vec3& p : s.pos) { if (p.x > 16.f && p.z < 99.f) { float& x = belt[band(p.z)]; x = std::min(x, p.x); } } } }
	const auto read = [&](const std::array<float, 14>& from, float z) { const float t = std::clamp((z - kLow) / kStep - 0.5f, 0.f, 12.99f); const size_t i = static_cast<size_t>(t); return Lerp(from[i], from[i + 1], t - static_cast<float>(i)); };
	for (std::vector<SkinSheet>& lod : ren.lods)
	{
		for (SkinSheet& s : lod)
		{
			if (s.name != "brown@sash") { continue; }
			for (size_t i = 0; i < s.pos.size(); ++i)
			{
				Vec3& p = s.pos[i]; if (p.x < 16.f || p.z > 99.f) { continue; }
				const float k = Smooth(99.f, 92.f, p.z), b = read(belt, p.z); if (b < 90.f) { p.x += std::min(0.f, read(cloth, p.z) + 0.6f - b) * k; }
				s.pull[i] = Blend(s.pull[i], m.Near(p, OverLegs, -1), k);
			}
		}
	}
	Align(ren);
}

// --- What the tools measure -----------------------------------------------------------------------------------------
Measures::Measures(const SkinBody& b) : ren(&b)
{
	for (const SkinSheet& s : b.lods[0])
	{
		const std::string tail = Tail(s.name);
		Under u = Under::Face; for (int i = 0; i < static_cast<int>(Under::Count); ++i) { if (tail == kUnder[i]) { u = static_cast<Under>(i); } }
		const uint32_t at = static_cast<uint32_t>(pos.size());
		pos.insert(pos.end(), s.pos.begin(), s.pos.end()); pull.insert(pull.end(), s.pull.begin(), s.pull.end());
		for (size_t i = 0; i < s.pos.size(); ++i)
		{
			const int bone = Main(s.pull[i]); const Vec3& p = s.pos[i]; uint32_t o = 0;
			switch (u)
			{
			case Under::Face: o = OverFace | (p.z > 167.f && (p.x < 13.f || p.z > 176.f) ? OverSkull : 0u); break;
			case Under::Hair: o = OverHair; break;
			case Under::Top: o = bone == 1 || bone == 15 || bone == 16 || bone == 0 ? OverTorso : OverSleeve; break;
			case Under::Sash: o = p.x > 16.f && p.z < 97.f ? 0u : OverSash; break;
			case Under::Fore: o = OverFore; break;
			case Under::Wrist: o = OverWrist; break;
			case Under::Hand: o = OverHand; break;
			case Under::Legs: o = OverLegs; break;
			case Under::Boot: o = OverBoot; break;
			default: o = OverScarf; break;
			}
			over.push_back(o);
		}
		for (size_t i = 0; i + 2 < s.idx.size(); i += 3)
		{
			const uint32_t a = at + s.idx[i], c = at + s.idx[i + 1], d = at + s.idx[i + 2]; const float y = pos[a].y + pos[c].y + pos[d].y;
			tris.push_back({a, c, d, over[a] | over[c] | over[d], static_cast<int8_t>(y < -0.3f ? -1 : y > 0.3f ? 1 : 0)});
		}
	}
	Vec3 hi = lo = pos[0];
	for (const Vec3& p : pos) { lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}; hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)}; }
	nx = static_cast<int>((hi.x - lo.x) / kCell) + 1; ny = static_cast<int>((hi.y - lo.y) / kCell) + 1; nz = static_cast<int>((hi.z - lo.z) / kCell) + 1;
	cells.resize(static_cast<size_t>(nx * ny * nz));
	for (uint32_t i = 0; i < pos.size(); ++i) { const Vec3 p = (pos[i] - lo) * (1.f / kCell); cells[static_cast<size_t>((static_cast<int>(p.z) * ny + static_cast<int>(p.y)) * nx + static_cast<int>(p.x))].push_back(i); }
}
Pull Measures::Near(const Vec3& p, uint32_t mask, int side) const
{
	struct Hit { float d; uint32_t i; };
	std::array<Hit, 7> best; size_t n = 0;
	const Vec3 c = (p - lo) * (1.f / kCell);
	const int cx = static_cast<int>(std::floor(c.x)), cy = static_cast<int>(std::floor(c.y)), cz = static_cast<int>(std::floor(c.z));
	for (int ring = 0; ring < 24; ++ring)
	{
		// Everything closer than the rings already searched is known.
		if (n == best.size() && best[n - 1].d < static_cast<float>((ring - 1) * (ring - 1)) * kCell * kCell) { break; }
		for (int z = cz - ring; z <= cz + ring; ++z)
		{
			for (int y = cy - ring; y <= cy + ring; ++y)
			{
				const bool shell = std::abs(z - cz) == ring || std::abs(y - cy) == ring;
				for (int x = cx - ring; x <= cx + ring; x += shell || ring == 0 ? 1 : 2 * ring)
				{
					if (x < 0 || y < 0 || z < 0 || x >= nx || y >= ny || z >= nz) { continue; }
					for (const uint32_t i : cells[static_cast<size_t>((z * ny + y) * nx + x)])
					{
						if (!(over[i] & mask) || (side != 0 && pos[i].y * static_cast<float>(side) < 0.f)) { continue; }
						const Vec3 o = pos[i] - p; Hit h{Dot(o, o), i};
						if (n == best.size() && h.d >= best[n - 1].d) { continue; }
						size_t k = n < best.size() ? n++ : n - 1;
						for (; k > 0 && best[k - 1].d > h.d; --k) { best[k] = best[k - 1]; }
						best[k] = h;
					}
				}
			}
		}
	}
	std::array<float, 64> sum{};
	for (size_t k = 0; k < n; ++k) { const float w = 1.f / (best[k].d + 0.6f); const Pull& q = pull[best[k].i]; for (size_t j = 0; j < 4; ++j) { sum[q.which[j]] += w * static_cast<float>(q.much[j]); } }
	Pull out; float all = 0.f; std::array<float, 4> much{};
	for (size_t j = 0; j < 4; ++j) { size_t top = 0; for (size_t b = 1; b < sum.size(); ++b) { if (sum[b] > sum[top]) { top = b; } } out.which[j] = static_cast<uint8_t>(top); much[j] = sum[top]; all += sum[top]; sum[top] = 0.f; }
	if (all <= 0.f) { return Bone(1); }
	int left = 255; for (size_t j = 1; j < 4; ++j) { const int v = static_cast<int>(much[j] / all * 255.f); out.much[j] = static_cast<uint8_t>(v); left -= v; }
	out.much[0] = static_cast<uint8_t>(left);
	return out;
}
float Measures::Reach(const Vec3& at, const Vec3& way, uint32_t mask) const
{
	float r = 0.f;
	for (size_t i = 0; i < pos.size(); ++i) { if (over[i] & mask) { r = std::max(r, Dot(pos[i] - at, way)); } }
	return r;
}

// --- The forge ------------------------------------------------------------------------------------------------------
static void SewOldSchool(Tailor& t, ArmorSet s, GearSlot g)
{
	switch (s)
	{
	case ArmorSet::Benikura: case ArmorSet::Tsukihara: SewYoroi(t, s, g); break;
	case ArmorSet::Sumikage: case ArmorSet::Zakuro: SewShinobi(t, s, g); break;
	case ArmorSet::Nagare: case ArmorSet::Hachisu: SewRoad(t, s, g); break;
	default: SewMask(t, s, g); break;
	}
}
ArmorForge::ArmorForge(const SkinBody& ren) : on(new Measures(ren)) {}
ArmorForge::~ArmorForge() { delete on; }
SkinBody ArmorForge::Make(ArmorSet s, GearSlot g) const
{
	SkinBody b; b.bind = on->ren->bind;
	for (int l = 0; l < static_cast<int>(on->ren->lods.size()); ++l)
	{
		Tailor t(*on, l);
		if (OldSchool(s)) { SewOldSchool(t, s, g); b.lods.push_back(std::move(t.sheets)); continue; }
		switch (GetSet(s).weight) { case Weight::Light: SewLight(t, s, g); break; case Weight::Medium: SewMedium(t, s, g); break; default: SewHeavy(t, s, g); break; }
		b.lods.push_back(std::move(t.sheets));
	}
	Align(b);
	return b;
}
} // namespace ab
