#pragma once
#include "ab/Api.h"
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace ab
{
/** A small JSON value. Parse failures return Null and set the error text. */
class AFTERBELLRULES_API Json
{
public:
	enum class Kind : unsigned char { Null, Bool, Number, String, Array, Object };
	Json() = default;
	Json(bool v) : kind(Kind::Bool), num(v ? 1.0 : 0.0) {}
	Json(double v) : kind(Kind::Number), num(v) {}
	Json(float v) : kind(Kind::Number), num(static_cast<double>(v)) {}
	Json(int v) : kind(Kind::Number), num(v) {}
	Json(std::string v) : kind(Kind::String), str(std::move(v)) {}
	Json(const char* v) : kind(Kind::String), str(v) {}

	static Json Array() { Json j; j.kind = Kind::Array; return j; }
	static Json Object() { Json j; j.kind = Kind::Object; return j; }
	static Json Parse(std::string_view text, std::string& error);

	Kind Type() const { return kind; }
	bool IsNull() const { return kind == Kind::Null; }
	bool IsString() const { return kind == Kind::String; }
	bool IsNumber() const { return kind == Kind::Number; }
	bool IsArray() const { return kind == Kind::Array; }
	bool IsObject() const { return kind == Kind::Object; }
	bool B(bool d = false) const { return kind == Kind::Bool ? num != 0.0 : d; }
	double N(double d = 0.0) const { return kind == Kind::Number ? num : d; }
	float F(float d = 0.f) const { return kind == Kind::Number ? static_cast<float>(num) : d; }
	int I(int d = 0) const;
	const std::string& S() const { return str; }

	const Json& operator[](const char* key) const;
	const std::vector<Json>& Items() const { return items; }
	const std::map<std::string, Json>& Fields() const { return fields; }
	Json& Set(const std::string& key, Json v) { fields[key] = std::move(v); return *this; }
	Json& Push(Json v) { items.push_back(std::move(v)); return *this; }
	std::string Dump() const;

private:
	void Write(std::string& out) const;
	Kind kind = Kind::Null;
	double num = 0.0;
	std::string str;
	std::vector<Json> items;
	std::map<std::string, Json> fields;
};

/** Stable text checksum used to detect damaged saves. */
AFTERBELLRULES_API unsigned int Checksum(std::string_view text);
} // namespace ab
