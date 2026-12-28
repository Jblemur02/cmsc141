#pragma once
#include "ab/Kit.h"
#include <string_view>

namespace ab
{
/** Display colours, sRGB. */
struct Ink { float r = 1.f, g = 1.f, b = 1.f, a = 1.f; constexpr Ink Dim(float k) const { return {r, g, b, a * k}; } };
enum class Face : uint8_t { Body, Bold, Title };
enum class Align : uint8_t { Left, Centre, Right };
struct UiVertex { float x, y; Ink c; };

/** Draws the interface into three kinds of command, so a renderer needs very little code. The page is 1080 units tall. */
class AFTERBELLRULES_API Canvas
{
public:
	enum class Kind : uint8_t { Mesh, Text, Map };
	struct Cmd
	{
		Kind kind = Kind::Mesh;
		std::vector<UiVertex> v;         // Mesh
		std::vector<uint32_t> i;
		float x = 0.f, y = 0.f, w = 0.f, h = 0.f, size = 0.f;  // Text: x is the anchor, y the top. Map: a rectangle.
		Ink ink;
		std::string text;
		Face face = Face::Body;
		Align align = Align::Left;
		float u0 = 0.f, v0 = 0.f, u1 = 1.f, v1 = 1.f;
	};
	struct Ruler { virtual ~Ruler() = default; virtual float Width(std::string_view s, float size, Face f) const = 0; };

	std::vector<Cmd> cmds;
	float width = 1920.f;
	const Ruler* ruler = nullptr;
	float textScale = 1.f;

	void Begin(float w, const Ruler* r, float scale) { cmds.clear(); width = w; ruler = r; textScale = scale; }
	void Poly(const std::vector<Vec2>& p, const Ink& c);        // convex, soft edged
	void Box(float x, float y, float w, float h, const Ink& c);
	void Fade(float x, float y, float w, float h, const Ink& from, const Ink& to, bool sideways = false);
	void Frame(float x, float y, float w, float h, float t, const Ink& c);
	void Line(float x0, float y0, float x1, float y1, float t, const Ink& c);
	void Disc(float x, float y, float r, const Ink& c, int sides = 0, float turn = 0.f);
	void Ring(float x, float y, float r, float t, const Ink& c, float from = 0.f, float span = 360.f, int sides = 0);
	void Map(float x, float y, float w, float h, float u0, float v0, float u1, float v1, const Ink& c);
	/** Returns the width drawn. */
	float Text(float x, float y, float size, std::string_view s, const Ink& c, Align a = Align::Left, Face f = Face::Body, bool shadow = false);
	float Measure(std::string_view s, float size, Face f = Face::Body) const;
	/** Wrapped text. Returns the height used. */
	float Para(float x, float y, float w, float size, std::string_view s, const Ink& c, Face f = Face::Body, Align a = Align::Left, bool shadow = false);
	std::vector<std::string> Wrap(std::string_view s, float w, float size, Face f = Face::Body) const;

private:
	Cmd& Mesh();
};
} // namespace ab
