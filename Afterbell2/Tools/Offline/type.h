#pragma once
// Reads glyph widths from a TrueType file, so page layouts can be checked with the real fonts.
#include "ab/Canvas.h"
#include <cstdio>
#include <map>

struct TypeFile
{
	std::vector<uint8_t> d;
	float em = 1000.f;
	std::map<uint32_t, float> adv;
	uint32_t U16(size_t o) const { return o + 1 < d.size() ? static_cast<uint32_t>(d[o]) << 8 | d[o + 1] : 0u; }
	uint32_t U32(size_t o) const { return U16(o) << 16 | U16(o + 2); }
	bool Load(const std::string& path)
	{
		FILE* f = std::fopen(path.c_str(), "rb");
		if (!f) { return false; }
		uint8_t b[4096]; size_t n = 0;
		while ((n = std::fread(b, 1, sizeof(b), f)) > 0) { d.insert(d.end(), b, b + n); }
		std::fclose(f);
		std::map<std::string, size_t> t;
		for (uint32_t i = 0; i < U16(4); ++i) { const size_t o = 12 + 16 * i; t[std::string(d.begin() + static_cast<ptrdiff_t>(o), d.begin() + static_cast<ptrdiff_t>(o) + 4)] = U32(o + 8); }
		em = static_cast<float>(U16(t["head"] + 18));
		const uint32_t metrics = U16(t["hhea"] + 34);
		const size_t cmap = t["cmap"], hmtx = t["hmtx"];
		for (uint32_t i = 0; i < U16(cmap + 2); ++i)
		{
			const size_t s = cmap + U32(cmap + 4 + 8 * i + 4);
			if (U16(s) != 4) { continue; }
			const uint32_t seg = U16(s + 6) / 2;
			for (uint32_t k = 0; k < seg; ++k)
			{
				const uint32_t end = U16(s + 14 + 2 * k), start = U16(s + 16 + 2 * seg + 2 * k), delta = U16(s + 16 + 4 * seg + 2 * k), off = U16(s + 16 + 6 * seg + 2 * k);
				for (uint32_t c = start; c <= end && c < 0x2100; ++c)
				{
					uint32_t g = off ? U16(s + 16 + 6 * seg + 2 * k + off + 2 * (c - start)) : c;
					if (g || !off) { g = (g + delta) & 0xffffu; }
					if (g) { adv[c] = static_cast<float>(U16(hmtx + 4 * std::min(g, metrics - 1))) / em; }
				}
			}
			return true;
		}
		return false;
	}
};
struct TypeRuler : ab::Canvas::Ruler
{
	TypeFile f[3];
	bool ok = false;
	mutable std::map<uint32_t, int> missing;
	explicit TypeRuler(const std::string& root)
	{
		const std::string p = root + "/Content/Afterbell/Fonts/";
		ok = f[0].Load(p + "AlegreyaSans-Regular.ttf") && f[1].Load(p + "AlegreyaSans-Bold.ttf") && f[2].Load(p + "Marcellus-Regular.ttf");
	}
	float Width(std::string_view s, float size, ab::Face face) const override
	{
		const TypeFile& t = f[static_cast<int>(face)];
		float w = 0.f;
		for (size_t i = 0; i < s.size();)
		{
			const uint8_t a = static_cast<uint8_t>(s[i]);
			uint32_t c = a; size_t n = 1;
			if (a >= 0xe0 && i + 2 < s.size()) { c = (a & 15u) << 12 | (static_cast<uint8_t>(s[i + 1]) & 63u) << 6 | (static_cast<uint8_t>(s[i + 2]) & 63u); n = 3; }
			else if (a >= 0xc0 && i + 1 < s.size()) { c = (a & 31u) << 6 | (static_cast<uint8_t>(s[i + 1]) & 63u); n = 2; }
			const auto it = t.adv.find(c);
			if (it == t.adv.end()) { ++missing[c]; w += 0.5f; } else { w += it->second; }
			i += n;
		}
		return w * size;
	}
};
