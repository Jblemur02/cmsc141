#include "ab/Json.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace ab
{
namespace
{
const Json kNull;

struct Parser
{
	std::string_view s;
	size_t i = 0;
	int depth = 0;
	std::string err;

	bool Fail(const char* why)
	{
		if (err.empty()) { err = std::string(why) + " at byte " + std::to_string(i); }
		return false;
	}
	void Ws() { while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) { ++i; } }
	bool Lit(std::string_view w)
	{
		if (s.substr(i, w.size()) != w) { return Fail("bad literal"); }
		i += w.size();
		return true;
	}
	static void Utf8(std::string& o, unsigned c)
	{
		if (c < 0x80) { o += static_cast<char>(c); }
		else if (c < 0x800) { o += static_cast<char>(0xC0 | (c >> 6)); o += static_cast<char>(0x80 | (c & 63)); }
		else if (c < 0x10000)
		{
			o += static_cast<char>(0xE0 | (c >> 12)); o += static_cast<char>(0x80 | ((c >> 6) & 63)); o += static_cast<char>(0x80 | (c & 63));
		}
		else
		{
			o += static_cast<char>(0xF0 | (c >> 18)); o += static_cast<char>(0x80 | ((c >> 12) & 63));
			o += static_cast<char>(0x80 | ((c >> 6) & 63)); o += static_cast<char>(0x80 | (c & 63));
		}
	}
	bool Hex4(unsigned& v)
	{
		v = 0;
		if (i + 4 > s.size()) { return Fail("short escape"); }
		for (int k = 0; k < 4; ++k)
		{
			const char c = s[i++];
			unsigned d = 0;
			if (c >= '0' && c <= '9') { d = static_cast<unsigned>(c - '0'); }
			else if (c >= 'a' && c <= 'f') { d = static_cast<unsigned>(c - 'a' + 10); }
			else if (c >= 'A' && c <= 'F') { d = static_cast<unsigned>(c - 'A' + 10); }
			else { return Fail("bad escape"); }
			v = v * 16 + d;
		}
		return true;
	}
	bool Str(std::string& o)
	{
		++i;
		while (i < s.size() && s[i] != '"')
		{
			const char c = s[i++];
			if (c != '\\') { o += c; continue; }
			if (i >= s.size()) { break; }
			const char e = s[i++];
			switch (e)
			{
			case 'n': o += '\n'; break;
			case 't': o += '\t'; break;
			case 'r': o += '\r'; break;
			case 'b': o += '\b'; break;
			case 'f': o += '\f'; break;
			case 'u':
			{
				unsigned v = 0;
				if (!Hex4(v)) { return false; }
				if (v >= 0xD800 && v < 0xDC00 && s.substr(i, 2) == "\\u")
				{
					i += 2;
					unsigned lo = 0;
					if (!Hex4(lo)) { return false; }
					v = 0x10000 + ((v - 0xD800) << 10) + (lo - 0xDC00);
				}
				Utf8(o, v);
				break;
			}
			default: o += e; break;
			}
		}
		if (i >= s.size()) { return Fail("unterminated string"); }
		++i;
		return true;
	}
	bool Value(Json& out)
	{
		Ws();
		if (i >= s.size()) { return Fail("unexpected end"); }
		if (++depth > 64) { return Fail("nested too deeply"); }
		bool ok = true;
		const char c = s[i];
		if (c == '{')
		{
			out = Json::Object();
			++i; Ws();
			if (i < s.size() && s[i] == '}') { ++i; }
			else
			{
				for (;;)
				{
					Ws();
					if (i >= s.size() || s[i] != '"') { ok = Fail("expected key"); break; }
					std::string key;
					Json v;
					if (!Str(key)) { ok = false; break; }
					Ws();
					if (i >= s.size() || s[i] != ':') { ok = Fail("expected colon"); break; }
					++i;
					if (!Value(v)) { ok = false; break; }
					out.Set(key, std::move(v));
					Ws();
					if (i < s.size() && s[i] == ',') { ++i; continue; }
					if (i < s.size() && s[i] == '}') { ++i; break; }
					ok = Fail("expected comma or brace"); break;
				}
			}
		}
		else if (c == '[')
		{
			out = Json::Array();
			++i; Ws();
			if (i < s.size() && s[i] == ']') { ++i; }
			else
			{
				for (;;)
				{
					Json v;
					if (!Value(v)) { ok = false; break; }
					out.Push(std::move(v));
					Ws();
					if (i < s.size() && s[i] == ',') { ++i; continue; }
					if (i < s.size() && s[i] == ']') { ++i; break; }
					ok = Fail("expected comma or bracket"); break;
				}
			}
		}
		else if (c == '"') { std::string v; ok = Str(v); out = Json(std::move(v)); }
		else if (c == 't') { ok = Lit("true"); out = Json(true); }
		else if (c == 'f') { ok = Lit("false"); out = Json(false); }
		else if (c == 'n') { ok = Lit("null"); out = Json(); }
		else
		{
			const size_t start = i;
			while (i < s.size() && ((s[i] >= '0' && s[i] <= '9') || s[i] == '-' || s[i] == '+' || s[i] == '.' || s[i] == 'e' || s[i] == 'E')) { ++i; }
			const std::string t(s.substr(start, i - start));
			char* endPtr = nullptr;
			const double v = std::strtod(t.c_str(), &endPtr);
			if (t.empty() || endPtr != t.c_str() + t.size() || !std::isfinite(v)) { ok = Fail("bad number"); }
			else { out = Json(v); }
		}
		--depth;
		return ok;
	}
};

void WriteStr(std::string& out, const std::string& v)
{
	out += '"';
	for (const char c : v)
	{
		if (c == '"') { out += "\\\""; }
		else if (c == '\\') { out += "\\\\"; }
		else if (c == '\n') { out += "\\n"; }
		else if (c == '\t') { out += "\\t"; }
		else if (c == '\r') { out += "\\r"; }
		else if (static_cast<unsigned char>(c) < 0x20)
		{
			char b[8];
			std::snprintf(b, sizeof(b), "\\u%04x", static_cast<unsigned>(static_cast<unsigned char>(c)));
			out += b;
		}
		else { out += c; }
	}
	out += '"';
}
} // namespace

Json Json::Parse(std::string_view text, std::string& error)
{
	Parser p;
	if (text.substr(0, 3) == "\xEF\xBB\xBF") { text.remove_prefix(3); }
	p.s = text;
	Json out;
	bool ok = p.Value(out);
	if (ok)
	{
		p.Ws();
		if (p.i != text.size()) { ok = p.Fail("trailing text"); }
	}
	error = p.err;
	return ok ? out : Json();
}

int Json::I(int d) const { return kind == Kind::Number ? static_cast<int>(std::lround(std::fmin(std::fmax(num, -2.0e9), 2.0e9))) : d; }

const Json& Json::operator[](const char* key) const
{
	const auto it = fields.find(key);
	return it == fields.end() ? kNull : it->second;
}

void Json::Write(std::string& out) const
{
	switch (kind)
	{
	case Kind::Null: out += "null"; break;
	case Kind::Bool: out += num != 0.0 ? "true" : "false"; break;
	case Kind::Number:
	{
		char b[40];
		if (num == std::floor(num) && std::fabs(num) < 1e15) { std::snprintf(b, sizeof(b), "%.0f", num); }
		else { std::snprintf(b, sizeof(b), "%.9g", num); }
		out += b;
		break;
	}
	case Kind::String: WriteStr(out, str); break;
	case Kind::Array:
	{
		out += '[';
		bool first = true;
		for (const Json& v : items) { if (!first) { out += ','; } first = false; v.Write(out); }
		out += ']';
		break;
	}
	case Kind::Object:
	{
		out += '{';
		bool first = true;
		for (const auto& kv : fields)
		{
			if (!first) { out += ','; }
			first = false;
			WriteStr(out, kv.first);
			out += ':';
			kv.second.Write(out);
		}
		out += '}';
		break;
	}
	}
}

std::string Json::Dump() const { std::string o; Write(o); return o; }

unsigned int Checksum(std::string_view text)
{
	unsigned int h = 2166136261u;
	for (const char c : text) { h = (h ^ static_cast<unsigned char>(c)) * 16777619u; }
	return h;
}
} // namespace ab
