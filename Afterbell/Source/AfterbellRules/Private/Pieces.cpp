#include "ab/Kit.h"
#include <functional>

// The building kit. Origins sit on the ground at the centre of each piece, fronts face +X, and
// foundations reach below the origin so a piece can stand on a slope.
namespace ab
{
namespace
{
using B = Builder;
constexpr float kDeep = 420.f;

void Posts(B& b, float hx, float hy, float z0, float z1, int nx, int ny, float r = 11.f)
{
	for (int i = 0; i <= nx; ++i)
	{
		const float x = Lerp(-hx, hx, static_cast<float>(i) / static_cast<float>(nx));
		for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {x, s * hy, (z0 + z1) * 0.5f}, {r, r, (z1 - z0) * 0.5f}, {}, false); }
	}
	for (int i = 1; i < ny; ++i)
	{
		const float y = Lerp(-hy, hy, static_cast<float>(i) / static_cast<float>(ny));
		for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {s * hx, y, (z0 + z1) * 0.5f}, {r, r, (z1 - z0) * 0.5f}, {}, false); }
	}
}

/** Lattice window on one wall. `out` is the wall normal (axis aligned). */
void Window(B& b, const Vec3& c, const Vec3& out, float w, float h, bool lit = true)
{
	const bool fx = std::fabs(out.x) > 0.5f;
	const auto H = [fx](float along, float up, float deep) { return fx ? Vec3(deep, along, up) : Vec3(along, deep, up); };
	const auto P = [fx](float along, float up) { return fx ? Vec3(0.f, along, up) : Vec3(along, 0.f, up); };
	b.Box(lit ? Mat::PaperLit : Mat::Plaster, c + out * 3.f, H(w, h, 3.f), {}, false);
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::WoodDark, c + out * 6.f + P(s * w, 0.f), H(5.f, h + 5.f, 6.f), {}, false);
		b.Box(Mat::WoodDark, c + out * 6.f + P(0.f, s * h), H(w + 5.f, 5.f, 6.f), {}, false);
	}
	const int n = std::max(1, static_cast<int>(w / 24.f));
	for (int i = 1; i < n * 2; ++i) { b.Box(Mat::WoodDark, c + out * 6.f + P(Lerp(-w, w, static_cast<float>(i) / static_cast<float>(n * 2)), 0.f), H(1.8f, h, 2.5f), {}, false); }
	for (const float s : {-0.45f, 0.45f}) { b.Box(Mat::WoodDark, c + out * 6.f + P(0.f, s * h), H(w, 1.8f, 2.5f), {}, false); }
}

void Rail(B& b, const Vec3& a, const Vec3& c, bool solid = true)
{
	const Vec3 d = c - a;
	const float len = Len(d), yaw = DirYaw(d);
	const Vec3 mid = Mix(a, c, 0.5f);
	b.Box(Mat::WoodDark, mid + Vec3(0.f, 0.f, 92.f), {len * 0.5f, 6.f, 6.f}, {0.f, yaw, 0.f}, false);
	b.Box(Mat::WoodDark, mid + Vec3(0.f, 0.f, 22.f), {len * 0.5f, 4.f, 4.f}, {0.f, yaw, 0.f}, false);
	b.Box(Mat::WoodRed, mid + Vec3(0.f, 0.f, 56.f), {len * 0.5f, 2.f, 22.f}, {0.f, yaw, 0.f}, false);
	const int n = std::max(1, static_cast<int>(len / 150.f));
	for (int i = 0; i <= n; ++i) { b.Box(Mat::WoodDark, Mix(a, c, static_cast<float>(i) / static_cast<float>(n)) + Vec3(0.f, 0.f, 52.f), {7.f, 7.f, 54.f}, {0.f, yaw, 0.f}, false); }
	if (solid) { b.SolidBox(mid + Vec3(0.f, 0.f, 49.f), {len * 0.5f, 7.f, 49.f}, {0.f, yaw, 0.f}); }
}

/** One storey: plaster walls, posts, beams and lit windows on all four sides. */
void Storey(B& b, float hx, float hy, float z0, float h, bool door, bool shopfront = false)
{
	const float z1 = z0 + h;
	b.Box(Mat::Plaster, {0.f, 0.f, (z0 + z1) * 0.5f}, {hx, hy, h * 0.5f}, {}, true, ST_Rough);
	const int nx = std::max(2, static_cast<int>(hx / 150.f)), ny = std::max(2, static_cast<int>(hy / 150.f));
	Posts(b, hx + 2.f, hy + 2.f, z0, z1, nx, ny);
	for (const float z : {z0 + 8.f, z1 - 10.f})
	{
		for (const float s : {-1.f, 1.f})
		{
			b.Box(Mat::WoodDark, {0.f, s * (hy + 4.f), z}, {hx + 14.f, 9.f, 10.f}, {}, false);
			b.Box(Mat::WoodDark, {s * (hx + 4.f), 0.f, z}, {9.f, hy + 14.f, 10.f}, {}, false);
		}
	}
	const float cz = z0 + h * 0.55f, wh = h * 0.25f;
	for (int i = 0; i < ny; ++i)
	{
		const float y = Lerp(-hy, hy, (static_cast<float>(i) + 0.5f) / static_cast<float>(ny)), w = hy / static_cast<float>(ny) - 26.f;
		if (door && i == ny / 2)
		{
			b.Box(Mat::WoodRed, {hx + 4.f, y, z0 + 110.f}, {5.f, 62.f, 108.f}, {}, false);
			b.Box(Mat::ClothRed, {hx + 16.f, y, z0 + 196.f}, {2.f, 70.f, 26.f}, {}, false);
		}
		else { Window(b, {hx, y, shopfront ? z0 + h * 0.5f : cz}, {1.f, 0.f, 0.f}, w, shopfront ? h * 0.34f : wh); }
		Window(b, {-hx, y, cz}, {-1.f, 0.f, 0.f}, w, wh, (i & 1) == 0);
	}
	for (int i = 0; i < nx; ++i)
	{
		const float x = Lerp(-hx, hx, (static_cast<float>(i) + 0.5f) / static_cast<float>(nx)), w = hx / static_cast<float>(nx) - 26.f;
		Window(b, {x, hy, cz}, {0.f, 1.f, 0.f}, w, wh, (i & 1) == 0);
		Window(b, {x, -hy, cz}, {0.f, -1.f, 0.f}, w, wh, (i & 1) == 1);
	}
}

/** Skirt roof between floors, kept as four sloped slabs so ledges are easy to read and grab. */
void Skirt(B& b, float hx, float hy, float z, float out, float drop)
{
	const auto Side = [&](const Vec3& dir, float half, float at)
	{
		const Vec3 side(-dir.y, dir.x, 0.f);
		const Vec3 i0 = dir * at - side * half + Vec3(0.f, 0.f, z), i1 = dir * at + side * half + Vec3(0.f, 0.f, z);
		const Vec3 o0 = dir * (at + out) - side * (half + out) + Vec3(0.f, 0.f, z - drop), o1 = dir * (at + out) + side * (half + out) + Vec3(0.f, 0.f, z - drop);
		const Vec3 t(0.f, 0.f, 12.f);
		b.Quad(Mat::RoofTile, i0, i1, o1, o0, {0.f, 0.f, 1.f});
		b.Quad(Mat::WoodDark, i0 - t, i1 - t, o1 - t, o0 - t, {0.f, 0.f, -1.f});
		b.Quad(Mat::RoofRidge, o0, o1, o1 - t, o0 - t, dir);
		const int n = std::max(4, static_cast<int>(half * 2.f / 60.f));
		for (int k = 0; k <= n; ++k)
		{
			const float f = static_cast<float>(k) / static_cast<float>(n);
			b.Tube(Mat::RoofTile, Mix(i0, i1, f) + Vec3(0.f, 0.f, 2.f), Mix(o0, o1, f) + Vec3(0.f, 0.f, 2.f), 7.f, 8.f, 5);
		}
		b.SolidHull({i0, i1, o0, o1, i0 - t, i1 - t, o0 - t, o1 - t}, ST_Rough);
	};
	Side({1.f, 0.f, 0.f}, hy, hx); Side({-1.f, 0.f, 0.f}, hy, hx);
	Side({0.f, 1.f, 0.f}, hx, hy); Side({0.f, -1.f, 0.f}, hx, hy);
}

void Plinth(B& b, float hx, float hy, float top, Mat m = Mat::Stone) { b.Box(m, {0.f, 0.f, (top - kDeep) * 0.5f}, {hx, hy, (top + kDeep) * 0.5f}, {}, true, ST_Rough); }

void HouseLow(B& b)
{
	Plinth(b, 430.f, 350.f, 30.f);
	Storey(b, 380.f, 300.f, 30.f, 300.f, true, true);
	b.Roof({0.f, 0.f, 330.f}, 520.f, 440.f, 270.f, 200.f, 46.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({450.f, s * 220.f, 316.f}, 1.f); }
}
void HouseTall(B& b)
{
	Plinth(b, 480.f, 400.f, 40.f);
	Storey(b, 430.f, 350.f, 40.f, 310.f, true, true);
	Skirt(b, 430.f, 350.f, 372.f, 120.f, 62.f);
	Storey(b, 370.f, 290.f, 350.f, 290.f, false);
	b.Box(Mat::WoodDark, {0.f, 0.f, 366.f}, {376.f, 296.f, 8.f}, {}, false);
	b.Roof({0.f, 0.f, 640.f}, 520.f, 440.f, 300.f, 190.f, 52.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({500.f, s * 260.f, 300.f}, 1.1f); }
	b.Cloth(Mat::ClothRed, {{452.f, -150.f, 600.f}, {458.f, -150.f, 500.f}, {452.f, -150.f, 400.f}}, {0.f, 1.f, 0.f}, 70.f);
}
void HouseTower(B& b)
{
	Plinth(b, 380.f, 380.f, 40.f);
	Storey(b, 330.f, 330.f, 40.f, 320.f, true);
	Skirt(b, 330.f, 330.f, 382.f, 110.f, 58.f);
	Storey(b, 290.f, 290.f, 360.f, 290.f, false);
	Skirt(b, 290.f, 290.f, 672.f, 105.f, 56.f);
	Storey(b, 250.f, 250.f, 650.f, 280.f, false);
	b.Roof({0.f, 0.f, 930.f}, 400.f, 400.f, 300.f, 60.f, 56.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({420.f, s * 300.f, 310.f}, 1.1f); b.Lantern({380.f, s * 240.f, 600.f}, 0.9f); }
}
/** Open ground floor with a doorway on both long sides: an interior that the streets run through. */
void TeaHouse(B& b)
{
	Plinth(b, 640.f, 520.f, 24.f);
	b.Box(Mat::WoodDark, {0.f, 0.f, 27.f}, {600.f, 480.f, 4.f}, {}, false);
	const auto Wall = [&b](const Vec3& c, const Vec3& h) { b.Box(Mat::Plaster, c, h, {}, true, ST_Rough); };
	const float z0 = 24.f, h = 340.f, cz = z0 + h * 0.5f;
	for (const float s : {-1.f, 1.f})
	{
		Wall({s * 590.f, 295.f, cz}, {10.f, 175.f, h * 0.5f});
		Wall({s * 590.f, -295.f, cz}, {10.f, 175.f, h * 0.5f});
		Wall({s * 590.f, 0.f, z0 + 295.f}, {10.f, 120.f, 45.f});
		Wall({0.f, s * 470.f, cz}, {600.f, 10.f, h * 0.5f});
		Window(b, {s * 600.f, 295.f, z0 + 180.f}, {s, 0.f, 0.f}, 120.f, 80.f);
		Window(b, {s * 600.f, -295.f, z0 + 180.f}, {s, 0.f, 0.f}, 120.f, 80.f);
		for (const float x : {-380.f, 0.f, 380.f}) { Window(b, {x, s * 480.f, z0 + 180.f}, {0.f, s, 0.f}, 130.f, 80.f); }
		b.Box(Mat::ClothBlue, {s * 604.f, 0.f, z0 + 228.f}, {2.f, 116.f, 24.f}, {}, false);
		for (const float t : {-1.f, 1.f})
		{
			b.Box(Mat::WoodDark, {s * 250.f, t * 230.f, cz}, {16.f, 16.f, h * 0.5f});
			b.Box(Mat::WoodDark, {s * 380.f, t * 330.f, z0 + 36.f}, {70.f, 45.f, 5.f}, {}, false);
			b.SolidBox({s * 380.f, t * 330.f, z0 + 20.f}, {70.f, 45.f, 20.f});
			b.Lantern({s * 250.f, t * 60.f, z0 + 330.f}, 1.f);
		}
	}
	Posts(b, 602.f, 482.f, z0, z0 + h, 4, 4, 13.f);
	b.Box(Mat::WoodDark, {0.f, 0.f, z0 + h + 8.f}, {620.f, 500.f, 10.f}, {}, true, ST_Rough);
	Skirt(b, 620.f, 500.f, z0 + h + 60.f, 140.f, 80.f);
	b.Box(Mat::WoodDark, {0.f, 0.f, z0 + h + 38.f}, {620.f, 500.f, 22.f}, {}, true, ST_Rough);
	Storey(b, 440.f, 330.f, z0 + h + 58.f, 250.f, false);
	b.Roof({0.f, 0.f, z0 + h + 308.f}, 590.f, 480.f, 300.f, 250.f, 56.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({720.f, s * 180.f, z0 + h - 24.f}, 1.2f); b.Lantern({-720.f, s * 180.f, z0 + h - 24.f}, 1.2f); }
}
void Hall(B& b)
{
	Plinth(b, 1100.f, 760.f, 120.f);
	for (int i = 0; i < 4; ++i) { b.Box(Mat::Stone, {1100.f + 40.f + 40.f * static_cast<float>(i), 0.f, 90.f - 30.f * static_cast<float>(i) - 200.f}, {22.f, 300.f, 200.f}); }
	const float z0 = 120.f, h = 460.f;
	b.Box(Mat::Plaster, {-900.f, 0.f, z0 + h * 0.5f}, {14.f, 620.f, h * 0.5f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::Plaster, {0.f, s * 620.f, z0 + h * 0.5f}, {900.f, 14.f, h * 0.5f}, {}, true, ST_Rough);
		b.Box(Mat::Plaster, {900.f, s * 420.f, z0 + h * 0.5f}, {14.f, 210.f, h * 0.5f}, {}, true, ST_Rough);
		for (int i = 0; i < 5; ++i) { Window(b, {-700.f + 350.f * static_cast<float>(i), s * 634.f, z0 + 240.f}, {0.f, s, 0.f}, 120.f, 120.f); }
		for (int i = 0; i < 4; ++i)
		{
			const float x = -600.f + 400.f * static_cast<float>(i);
			b.Tube(Mat::WoodRed, {x, s * 330.f, z0}, {x, s * 330.f, z0 + h}, 26.f, 24.f, 10, true);
			b.Lantern({x, s * 200.f, z0 + h - 20.f}, 1.6f);
		}
		for (int i = 0; i < 3; ++i) { b.Tube(Mat::WoodRed, {1040.f, s * (180.f + 230.f * static_cast<float>(i)), z0}, {1040.f, s * (180.f + 230.f * static_cast<float>(i)), z0 + h}, 24.f, 22.f, 10, true); }
	}
	b.Box(Mat::WoodDark, {0.f, 0.f, z0 + h + 14.f}, {1070.f, 730.f, 16.f}, {}, true, ST_Rough);
	Skirt(b, 960.f, 640.f, z0 + h + 130.f, 260.f, 130.f);
	b.Box(Mat::Plaster, {0.f, 0.f, z0 + h + 110.f}, {960.f, 640.f, 90.f}, {}, true, ST_Rough);
	b.Roof({0.f, 0.f, z0 + h + 200.f}, 1180.f, 860.f, 520.f, 560.f, 90.f);
}
void FlatRoofHall(B& b)
{
	Plinth(b, 780.f, 560.f, 40.f);
	Storey(b, 720.f, 500.f, 40.f, 380.f, true);
	b.Box(Mat::WoodDark, {0.f, 0.f, 434.f}, {800.f, 580.f, 16.f}, {}, true, ST_Rough);
	Rail(b, {780.f, -560.f, 450.f}, {780.f, 560.f, 450.f});
	Rail(b, {-780.f, -560.f, 450.f}, {-780.f, 560.f, 450.f});
	for (const float s : {-1.f, 1.f}) { b.Lantern({700.f, s * 480.f, 418.f}, 1.f); }
}
void StallOf(B& b, Mat cloth)
{
	for (const float x : {-130.f, 130.f}) { for (const float y : {-170.f, 170.f}) { b.Box(Mat::WoodDark, {x, y, 110.f}, {6.f, 6.f, 118.f}, {}, false); } }
	b.Box(Mat::WoodDark, {40.f, 0.f, 44.f}, {55.f, 160.f, 44.f});
	for (int i = 0; i < 5; ++i) { b.Ball(i % 2 ? Mat::Gold : Mat::ClothRed, {30.f + 14.f * static_cast<float>(i % 3), -120.f + 60.f * static_cast<float>(i), 98.f}, {16.f, 16.f, 13.f}, 7, 5); }
	// A tight awning: solid enough to run and vault across.
	std::vector<Vec3> line;
	for (int i = 0; i <= 6; ++i) { const float t = static_cast<float>(i) / 6.f; line.push_back({Lerp(-170.f, 190.f, t), 0.f, Lerp(262.f, 214.f, t) - std::sin(t * kPi) * 10.f}); }
	b.Cloth(cloth, line, {0.f, 1.f, 0.f}, 400.f);
	for (int i = 0; i < 8; ++i) { const float y = -175.f + 50.f * static_cast<float>(i); b.Quad(cloth, {190.f, y - 25.f, 214.f}, {190.f, y + 25.f, 214.f}, {192.f, y + 16.f, 188.f}, {192.f, y - 16.f, 188.f}, {1.f, 0.f, 0.f}); }
	b.SolidHull({{-170.f, -200.f, 262.f}, {-170.f, 200.f, 262.f}, {190.f, -200.f, 214.f}, {190.f, 200.f, 214.f}, {-170.f, -200.f, 252.f}, {-170.f, 200.f, 252.f}, {190.f, -200.f, 204.f}, {190.f, 200.f, 204.f}});
	b.Lantern({150.f, 150.f, 212.f}, 0.9f);
}
/** Crownreach's bell tower: 62 m, climbable stone and timber, with resting ledges every storey. */
void BellTower(B& b)
{
	b.Box(Mat::StoneMoss, {0.f, 0.f, 200.f - kDeep * 0.5f}, {900.f, 900.f, 200.f + kDeep * 0.5f}, {}, true, ST_Rough);
	float h = 620.f, z = 400.f;
	for (int i = 0; i < 6; ++i)
	{
		const float tall = i == 0 ? 1100.f : 720.f;
		b.Box(i < 3 ? Mat::Stone : Mat::Plaster, {0.f, 0.f, z + tall * 0.5f}, {h, h, tall * 0.5f}, {}, true, ST_Rough);
		for (const float s : {-1.f, 1.f})
		{
			for (int k = -1; k <= 1; ++k)
			{
				Window(b, {s * h, static_cast<float>(k) * h * 0.55f, z + tall * 0.55f}, {s, 0.f, 0.f}, h * 0.16f, 110.f, k == 0);
				Window(b, {static_cast<float>(k) * h * 0.55f, s * h, z + tall * 0.55f}, {0.f, s, 0.f}, h * 0.16f, 110.f, k == 0);
			}
			for (const float t : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {s * h, t * h, z + tall * 0.5f}, {22.f, 22.f, tall * 0.5f}, {}, false); }
		}
		// String courses are the handholds and rests.
		for (float c = z + 240.f; c < z + tall - 100.f; c += 300.f) { b.Box(Mat::WoodDark, {0.f, 0.f, c}, {h + 34.f, h + 34.f, 12.f}, {}, true, ST_Rough); }
		z += tall;
		Skirt(b, h, h, z + 70.f, 210.f, 105.f);
		b.Box(Mat::WoodDark, {0.f, 0.f, z + 35.f}, {h, h, 35.f}, {}, true, ST_Rough);
		z += 70.f;
		h -= 45.f;
	}
	// Belfry.
	b.Box(Mat::WoodDark, {0.f, 0.f, z + 10.f}, {h, h, 10.f}, {}, true, ST_Rough);
	for (const float x : {-1.f, 1.f}) { for (const float y : {-1.f, 1.f}) { b.Tube(Mat::WoodRed, {x * h * 0.86f, y * h * 0.86f, z}, {x * h * 0.86f, y * h * 0.86f, z + 700.f}, 26.f, 24.f, 8, true); } }
	b.Lathe(Mat::Bronze, {0.f, 0.f, z + 250.f}, {{150.f, 0.f}, {146.f, 30.f}, {120.f, 120.f}, {108.f, 220.f}, {84.f, 290.f}, {30.f, 320.f}, {12.f, 380.f}}, 20);
	b.SolidBox({0.f, 0.f, z + 410.f}, {105.f, 105.f, 150.f});
	b.Box(Mat::WoodDark, {0.f, 0.f, z + 650.f}, {h * 0.9f, 20.f, 20.f}, {}, false);
	b.Roof({0.f, 0.f, z + 700.f}, h + 190.f, h + 190.f, 560.f, 40.f, 90.f);
}
void Pagoda(B& b)
{
	Plinth(b, 620.f, 620.f, 90.f, Mat::StoneMoss);
	float h = 470.f, z = 90.f;
	for (int i = 0; i < 5; ++i)
	{
		Storey(b, h, h, z, 330.f, i == 0);
		z += 330.f;
		if (i < 4) { Skirt(b, h, h, z + 30.f, 180.f, 90.f); b.Box(Mat::WoodDark, {0.f, 0.f, z + 15.f}, {h, h, 15.f}, {}, true, ST_Rough); z += 30.f; }
		for (const float s : {-1.f, 1.f}) { b.Lantern({h + 120.f, s * (h + 120.f), z - 80.f}, 1.f); }
		h -= 62.f;
	}
	b.Roof({0.f, 0.f, z}, h + 260.f, h + 260.f, 420.f, 30.f, 80.f);
	b.Tube(Mat::Gold, {0.f, 0.f, z + 430.f}, {0.f, 0.f, z + 760.f}, 14.f, 3.f, 8);
	for (int i = 0; i < 5; ++i) { const float q = z + 470.f + 45.f * static_cast<float>(i); b.Tube(Mat::Gold, {0.f, 0.f, q}, {0.f, 0.f, q + 10.f}, 42.f - 6.f * static_cast<float>(i), 38.f - 6.f * static_cast<float>(i), 12); }
}
void GateWall(B& b)
{
	b.Box(Mat::Stone, {0.f, 0.f, 700.f - kDeep}, {300.f, 1600.f, 700.f + kDeep}, {}, true, ST_Rough);
	b.Box(Mat::StoneMoss, {0.f, 0.f, -kDeep + 60.f}, {340.f, 1602.f, kDeep}, {}, true, ST_Rough);
	for (int i = 0; i < 12; ++i) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::Stone, {s * 270.f, -1466.f + 266.6f * static_cast<float>(i), 1036.f}, {30.f, 80.f, 60.f}, {}, false); } }
	for (const float s : {-1.f, 1.f}) { b.SolidBox({s * 270.f, 0.f, 1030.f}, {30.f, 1600.f, 50.f}, {}, ST_Rough); }
	for (const float s : {-1.f, 1.f}) { b.Cloth(Mat::ClothRed, {{s * 306.f, 0.f, 860.f}, {s * 312.f, 0.f, 600.f}, {s * 306.f, 0.f, 340.f}}, {0.f, 1.f, 0.f}, 170.f); b.Tube(Mat::Gold, {s * 316.f, 0.f, 620.f}, {s * 318.f, 0.f, 620.f}, 48.f, 48.f, 16); }
}
void GateArch(B& b)
{
	// Two piers with a 14 m wide passage between them, and a gatehouse above.
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::Stone, {0.f, s * 1150.f, 850.f - kDeep}, {480.f, 450.f, 850.f + kDeep}, {}, true, ST_Rough);
		b.Cloth(Mat::ClothRed, {{486.f, s * 1150.f, 1250.f}, {494.f, s * 1150.f, 900.f}, {486.f, s * 1150.f, 560.f}}, {0.f, 1.f, 0.f}, 230.f);
		b.Tube(Mat::Gold, {496.f, s * 1150.f, 930.f}, {499.f, s * 1150.f, 930.f}, 62.f, 62.f, 18);
	}
	b.Box(Mat::Stone, {0.f, 0.f, 1130.f}, {440.f, 700.f, 210.f}, {}, true, ST_Rough);
	for (int i = 0; i < 14; ++i)
	{
		// Arch ring, visual only under the solid lintel.
		const float a0 = kPi * static_cast<float>(i) / 14.f, a1 = kPi * static_cast<float>(i + 1) / 14.f;
		const Vec3 p0(0.f, std::cos(a0) * 700.f, 320.f + std::sin(a0) * 600.f), p1(0.f, std::cos(a1) * 700.f, 320.f + std::sin(a1) * 600.f);
		for (const float x : {-440.f, 440.f}) { b.Quad(Mat::Stone, {x, p0.y, p0.z}, {x, p1.y, p1.z}, {x, p1.y, 930.f}, {x, p0.y, 930.f}, {x, 0.f, 0.f}); }
		b.Quad(Mat::StoneDark, {-440.f, p0.y, p0.z}, {440.f, p0.y, p0.z}, {440.f, p1.y, p1.z}, {-440.f, p1.y, p1.z}, {0.f, -p0.y, -300.f});
	}
	b.Box(Mat::Stone, {0.f, 0.f, 1360.f}, {540.f, 1660.f, 20.f}, {}, true, ST_Rough);
	Storey(b, 330.f, 760.f, 1380.f, 340.f, false);
	b.Roof({0.f, 0.f, 1720.f}, 560.f, 1000.f, 380.f, 40.f, 80.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({500.f, s * 640.f, 1330.f}, 2.2f); }
}
void PierPiece(B& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, 0.f}, {900.f, 240.f, 14.f});
	for (int i = 0; i < 5; ++i) { for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodDark, {-800.f + 400.f * static_cast<float>(i), s * 225.f, -700.f}, {-800.f + 400.f * static_cast<float>(i), s * 225.f, 70.f}, 17.f, 15.f, 8, true); } }
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::Rope, {-800.f, s * 225.f, 56.f}, {800.f, s * 225.f, 56.f}, 3.f, 3.f, 5); }
}
void BridgePiece(B& b)
{
	// Arched stone bridge, 60 m long, walkable grade.
	const int n = 12;
	const auto Z = [](float t) { return 460.f * (1.f - (2.f * t - 1.f) * (2.f * t - 1.f)); };
	for (int i = 0; i < n; ++i)
	{
		const float t0 = static_cast<float>(i) / static_cast<float>(n), t1 = static_cast<float>(i + 1) / static_cast<float>(n);
		const float x0 = Lerp(-3000.f, 3000.f, t0), x1 = Lerp(-3000.f, 3000.f, t1), z0 = Z(t0), z1 = Z(t1);
		const float u0 = z0 - 150.f, u1 = z1 - 150.f;
		b.Quad(Mat::Cobble, {x0, -320.f, z0}, {x1, -320.f, z1}, {x1, 320.f, z1}, {x0, 320.f, z0}, {0.f, 0.f, 1.f});
		b.Quad(Mat::StoneDark, {x0, -320.f, u0}, {x1, -320.f, u1}, {x1, 320.f, u1}, {x0, 320.f, u0}, {0.f, 0.f, -1.f});
		b.SolidHull({{x0, -320.f, z0}, {x1, -320.f, z1}, {x1, 320.f, z1}, {x0, 320.f, z0}, {x0, -320.f, u0}, {x1, -320.f, u1}, {x1, 320.f, u1}, {x0, 320.f, u0}}, ST_Rough);
		for (const float s : {-1.f, 1.f})
		{
			b.Quad(Mat::Stone, {x0, s * 320.f, z0 + 95.f}, {x1, s * 320.f, z1 + 95.f}, {x1, s * 320.f, u1}, {x0, s * 320.f, u0}, {0.f, s, 0.f});
			b.Quad(Mat::Stone, {x0, s * 284.f, z0 + 95.f}, {x1, s * 284.f, z1 + 95.f}, {x1, s * 284.f, z1}, {x0, s * 284.f, z0}, {0.f, -s, 0.f});
			b.Quad(Mat::Stone, {x0, s * 284.f, z0 + 95.f}, {x1, s * 284.f, z1 + 95.f}, {x1, s * 320.f, z1 + 95.f}, {x0, s * 320.f, z0 + 95.f}, {0.f, 0.f, 1.f});
			b.SolidHull({{x0, s * 284.f, z0 + 95.f}, {x1, s * 284.f, z1 + 95.f}, {x1, s * 320.f, z1 + 95.f}, {x0, s * 320.f, z0 + 95.f}, {x0, s * 284.f, z0}, {x1, s * 284.f, z1}, {x1, s * 320.f, z1}, {x0, s * 320.f, z0}}, ST_Rough);
		}
	}
	for (const float x : {-1500.f, 0.f, 1500.f}) { b.Box(Mat::StoneMoss, {x, 0.f, -500.f + (x == 0.f ? 200.f : 80.f)}, {150.f, 290.f, 640.f}, {}, true, ST_Rough); }
	for (const float x : {-1500.f, 1500.f}) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::Stone, {x, s * 302.f, 470.f}, {24.f, 24.f, 46.f}, {}, false); b.Ball(Mat::LanternGlow, {x, s * 302.f, 536.f}, {20.f, 20.f, 24.f}, 8, 6); } }
}
void BridgeSpan(B& b)
{
	// Straight section, 40 m, used by the raised bridge and high crossings.
	b.Box(Mat::Cobble, {0.f, 0.f, -30.f}, {2000.f, 280.f, 30.f}, {}, true, ST_Rough);
	b.Box(Mat::Stone, {0.f, 0.f, -90.f}, {2000.f, 200.f, 40.f}, {}, false);
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::Stone, {0.f, s * 262.f, 40.f}, {2000.f, 18.f, 44.f}, {}, true, ST_Rough);
		for (int i = 0; i < 9; ++i) { b.Box(Mat::StoneMoss, {-1900.f + 475.f * static_cast<float>(i), s * 262.f, 58.f}, {26.f, 26.f, 62.f}, {}, false); }
	}
}
void WallPiece(B& b)
{
	b.Box(Mat::Plaster, {0.f, 0.f, 130.f - kDeep * 0.5f}, {18.f, 400.f, 130.f + kDeep * 0.5f}, {}, true, ST_Rough);
	b.Box(Mat::Stone, {0.f, 0.f, 20.f - kDeep * 0.5f}, {26.f, 402.f, 20.f + kDeep * 0.5f}, {}, false);
	b.Box(Mat::RoofTile, {16.f, 0.f, 268.f}, {30.f, 402.f, 7.f}, {-24.f, 0.f, 0.f}, false);
	b.Box(Mat::RoofTile, {-16.f, 0.f, 268.f}, {30.f, 402.f, 7.f}, {24.f, 0.f, 0.f}, false);
	b.Tube(Mat::RoofRidge, {0.f, -402.f, 282.f}, {0.f, 402.f, 282.f}, 9.f, 9.f, 6);
	b.SolidBox({0.f, 0.f, 268.f}, {36.f, 400.f, 18.f}, {}, ST_Rough);
}
void StairsPiece(B& b)
{
	// Climbs 4 m over 8 m along +X. A ramp solid keeps footing smooth.
	for (int i = 0; i < 20; ++i) { const float z = 20.f * static_cast<float>(i + 1); b.Box(Mat::Stone, {-380.f + 40.f * static_cast<float>(i), 0.f, z * 0.5f - 100.f}, {20.f, 300.f, z * 0.5f + 100.f}, {}, false); }
	b.SolidHull({{-420.f, -300.f, 0.f}, {-420.f, 300.f, 0.f}, {400.f, -300.f, 404.f}, {400.f, 300.f, 404.f}, {-420.f, -300.f, -200.f}, {-420.f, 300.f, -200.f}, {400.f, -300.f, -200.f}, {400.f, 300.f, -200.f}}, ST_Rough);
	for (const float s : {-1.f, 1.f}) { b.Quad(Mat::StoneMoss, {-420.f, s * 316.f, 60.f}, {400.f, s * 316.f, 470.f}, {400.f, s * 316.f, -200.f}, {-420.f, s * 316.f, -200.f}, {0.f, s, 0.f}); }
}
void LanternPost(B& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, 170.f}, {9.f, 9.f, 180.f});
	b.Box(Mat::WoodDark, {34.f, 0.f, 330.f}, {46.f, 6.f, 6.f}, {}, false);
	b.Lantern({68.f, 0.f, 324.f}, 1.2f);
	b.Box(Mat::Stone, {0.f, 0.f, 0.f}, {24.f, 24.f, 26.f}, {}, false);
}
void BannerPiece(B& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, 300.f}, {8.f, 8.f, 320.f});
	b.Box(Mat::WoodDark, {0.f, 60.f, 590.f}, {5.f, 80.f, 5.f}, {}, false);
	b.Cloth(Mat::ClothRed, {{0.f, 75.f, 584.f}, {10.f, 75.f, 480.f}, {-6.f, 75.f, 360.f}, {8.f, 75.f, 230.f}}, {0.f, 1.f, 0.f}, 110.f);
	b.Tube(Mat::Gold, {12.f, 75.f, 440.f}, {14.f, 75.f, 440.f}, 34.f, 34.f, 16);
}
/** A taut line across X from -1000 to +1000 with prayer flags. Sag is small so its solid stays one box. */
void RopePiece(B& b)
{
	b.Tube(Mat::Rope, {-1000.f, 0.f, 0.f}, {1000.f, 0.f, 0.f}, 5.f, 5.f, 6);
	b.SolidBox({0.f, 0.f, 0.f}, {1000.f, 12.f, 5.f}, {}, ST_Wire);
	const Mat flags[4] = {Mat::ClothRed, Mat::ClothCream, Mat::ClothTeal, Mat::ClothBlue};
	for (int i = 0; i < 14; ++i) { const float x = -910.f + 140.f * static_cast<float>(i); b.Tri(flags[i % 4], {x - 26.f, 0.f, -4.f}, {x + 26.f, 0.f, -4.f}, {x, 4.f, -84.f}, {0.f, 1.f, 0.f}); b.Tri(flags[i % 4], {x - 26.f, 0.f, -4.f}, {x + 26.f, 0.f, -4.f}, {x, 3.f, -84.f}, {0.f, -1.f, 0.f}); }
}
void BeamPole(B& b)
{
	// A bar that projects 3 m along +X, for swinging.
	b.Tube(Mat::WoodDark, {0.f, 0.f, 0.f}, {320.f, 0.f, 0.f}, 8.f, 7.f, 8);
	b.SolidBox({160.f, 0.f, 0.f}, {160.f, 8.f, 8.f}, {}, ST_Beam);
	b.Cloth(Mat::ClothRed, {{300.f, 0.f, -8.f}, {302.f, 0.f, -60.f}}, {0.f, 1.f, 0.f}, 26.f);
}
void BellAnchor(B& b)
{
	b.Lathe(Mat::Bronze, {0.f, 0.f, -60.f}, {{44.f, 0.f}, {40.f, 14.f}, {32.f, 44.f}, {22.f, 68.f}, {6.f, 78.f}}, 14);
	b.Ball(Mat::SpiritGold, {0.f, 0.f, -58.f}, {14.f, 14.f, 14.f}, 8, 6);
	b.Tube(Mat::Rope, {0.f, 0.f, 18.f}, {0.f, 0.f, 120.f}, 3.f, 3.f, 5);
}
void Crate(B& b) { b.Box(Mat::WoodDark, {0.f, 0.f, 50.f}, {52.f, 52.f, 50.f}); for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodRed, {0.f, 0.f, 50.f + s * 44.f}, {55.f, 55.f, 5.f}, {}, false); } }
void Barrel(B& b) { b.Lathe(Mat::WoodDark, {}, {{30.f, 0.f}, {38.f, 30.f}, {40.f, 50.f}, {38.f, 72.f}, {30.f, 100.f}, {0.1f, 100.f}}, 14); b.Tube(Mat::Bronze, {0.f, 0.f, 22.f}, {0.f, 0.f, 28.f}, 38.f, 39.f, 14); b.Tube(Mat::Bronze, {0.f, 0.f, 74.f}, {0.f, 0.f, 80.f}, 39.f, 38.f, 14); b.SolidBox({0.f, 0.f, 50.f}, {32.f, 32.f, 50.f}); }
void FencePiece(B& b) { Rail(b, {0.f, -300.f, 0.f}, {0.f, 300.f, 0.f}); }
void Cart(B& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, 80.f}, {120.f, 70.f, 8.f});
	b.Box(Mat::WoodRed, {0.f, 68.f, 104.f}, {120.f, 4.f, 20.f}, {}, false); b.Box(Mat::WoodRed, {0.f, -68.f, 104.f}, {120.f, 4.f, 20.f}, {}, false);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodDark, {-20.f, s * 78.f, 56.f}, {-20.f, s * 86.f, 56.f}, 56.f, 56.f, 16); b.Tube(Mat::WoodDark, {120.f, s * 40.f, 76.f}, {250.f, s * 34.f, 60.f}, 5.f, 5.f, 6); }
	b.Ball(Mat::ClothCream, {-30.f, 0.f, 106.f}, {60.f, 52.f, 34.f}, 10, 7);
}
void Tree(B& b, float h, float spread, int tiers, Mat leaf)
{
	b.Tube(Mat::Bark, {0.f, 0.f, -120.f}, {0.f, 0.f, h * 0.92f}, h * 0.026f, h * 0.006f, 8);
	b.SolidBox({0.f, 0.f, h * 0.3f}, {h * 0.02f, h * 0.02f, h * 0.3f + 60.f}, {}, ST_Rough);
	Rng r(static_cast<uint32_t>(h));
	for (int i = 0; i < tiers; ++i)
	{
		const float t = static_cast<float>(i) / static_cast<float>(tiers), z = Lerp(h * 0.22f, h * 0.97f, t), w = spread * (1.f - t * 0.88f);
		// Ragged skirts of boughs rather than clean cones.
		const int n = 9;
		for (int k = 0; k < n; ++k)
		{
			const float a = 360.f * (static_cast<float>(k) + r.R(-0.3f, 0.3f)) / static_cast<float>(n) + t * 200.f, len = w * r.R(0.72f, 1.1f);
			const Vec3 d = YawDir(a), s = YawRight(a) * (len * 0.42f);
			const Vec3 root(0.f, 0.f, z + h * 0.05f), tip = d * len + Vec3(0.f, 0.f, z - len * 0.36f), mid = d * (len * 0.62f) + Vec3(0.f, 0.f, z - len * 0.08f);
			b.Tri(leaf, root, mid - s, tip, d + Vec3(0.f, 0.f, 1.4f)); b.Tri(leaf, root, mid + s, tip, d + Vec3(0.f, 0.f, 1.4f));
			b.Tri(leaf, root, mid - s, tip, -d - Vec3(0.f, 0.f, 1.4f)); b.Tri(leaf, root, mid + s, tip, -d - Vec3(0.f, 0.f, 1.4f));
		}
	}
}
void MapleTree(B& b)
{
	b.Tube(Mat::Bark, {0.f, 0.f, -100.f}, {30.f, 10.f, 240.f}, 34.f, 22.f, 8);
	b.SolidBox({10.f, 0.f, 110.f}, {22.f, 22.f, 150.f}, {}, ST_Rough);
	Rng r(41u);
	for (int i = 0; i < 6; ++i)
	{
		const Vec3 e = Vec3(30.f, 10.f, 240.f) + YawDir(60.f * static_cast<float>(i) + r.R(-20.f, 20.f)) * r.R(160.f, 260.f) + Vec3(0.f, 0.f, r.R(90.f, 240.f));
		b.Tube(Mat::Bark, {30.f, 10.f, 235.f}, e, 16.f, 5.f, 6);
		for (int k = 0; k < 26; ++k)
		{
			const Vec3 c = e + Vec3(r.R(-150.f, 150.f), r.R(-150.f, 150.f), r.R(-60.f, 80.f));
			const Vec3 u = YawDir(r.R(0.f, 360.f)) * r.R(34.f, 58.f), v = Vec3(-u.y, u.x, r.R(-22.f, 22.f));
			b.Quad(Mat::Maple, c - u, c - v * 0.8f, c + u, c + v * 0.8f, {0.f, 0.f, 1.f});
			b.Quad(Mat::Maple, c - u, c - v * 0.8f, c + u, c + v * 0.8f, {0.f, 0.f, -1.f});
		}
	}
}
void DeadTreePiece(B& b)
{
	b.Tube(Mat::DeadBark, {0.f, 0.f, -100.f}, {20.f, 0.f, 420.f}, 58.f, 30.f, 9, true);
	Rng r(9u);
	for (int i = 0; i < 7; ++i) { const float z = 200.f + 34.f * static_cast<float>(i); const Vec3 s(14.f, 0.f, z), e = s + YawDir(51.f * static_cast<float>(i)) * r.R(120.f, 230.f) + Vec3(0.f, 0.f, r.R(60.f, 190.f)); b.Tube(Mat::DeadBark, s, e, 14.f, 3.f, 6); b.Tube(Mat::DeadBark, Mix(s, e, 0.6f), Mix(s, e, 0.6f) + YawDir(51.f * static_cast<float>(i) + 60.f) * 70.f + Vec3(0.f, 0.f, 50.f), 6.f, 1.f, 5); }
}
/** Faceted stone built from a noisy ball, with a hull that follows it. */
void Stone(B& b, const Vec3& r, uint32_t seed, Mat m, const Vec3& at = {}, int seg = 12, int rings = 8, bool solid = true)
{
	std::vector<Vec3> grid;
	for (int j = 0; j <= rings; ++j)
	{
		const float ph = kPi * static_cast<float>(j) / static_cast<float>(rings);
		for (int i = 0; i <= seg; ++i)
		{
			const float th = 2.f * kPi * static_cast<float>(i % seg) / static_cast<float>(seg);
			const float n = 0.74f + 0.4f * Hash2(j == 0 || j == rings ? 0 : i % seg, j, seed);
			grid.push_back(at + Vec3(std::sin(ph) * std::cos(th) * r.x, std::sin(ph) * std::sin(th) * r.y, std::cos(ph) * r.z) * n);
		}
	}
	const int cols = seg + 1;
	for (int j = 0; j < rings; ++j)
	{
		for (int i = 0; i < seg; ++i)
		{
			const auto G = [&](int c, int q) { return grid[static_cast<size_t>(q * cols + c)]; };
			const Vec3 f = G(i, j) + G(i + 1, j + 1) - at * 2.f;
			b.Tri(m, G(i, j), G(i + 1, j), G(i, j + 1), f);
			b.Tri(m, G(i + 1, j), G(i + 1, j + 1), G(i, j + 1), f);
		}
	}
	if (solid)
	{
		std::vector<Vec3> pts;
		for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(60.f * static_cast<float>(i)); pts.push_back(at + Vec3(d.x * r.x * 0.62f, d.y * r.y * 0.62f, r.z * 0.6f)); pts.push_back(at + Vec3(d.x * r.x * 0.86f, d.y * r.y * 0.86f, -r.z * 0.4f)); }
		b.SolidHull(pts, ST_Rough);
	}
}
/** Climbable crag: stacked blocks with ledges, 24 m tall. */
void CliffPiece(B& b)
{
	const float w[5] = {1150.f, 1040.f, 900.f, 790.f, 640.f};
	float z = -kDeep;
	for (int i = 0; i < 5; ++i)
	{
		const float h = i == 0 ? 460.f + kDeep : 480.f;
		const Vec3 c(-40.f * static_cast<float>(i), (i % 2 ? 50.f : -40.f), z + h * 0.5f);
		b.Box(Mat::Rock, c, {w[i] * 0.62f, w[i], h * 0.5f}, {0.f, (i % 2 ? 5.f : -4.f), 0.f}, true, ST_Rough);
		b.Box(Mat::StoneMoss, c + Vec3(0.f, 0.f, h * 0.5f + 3.f), {w[i] * 0.6f, w[i] * 0.97f, 6.f}, {0.f, (i % 2 ? 5.f : -4.f), 0.f}, false);
		z += h;
	}
	for (int i = 0; i < 6; ++i) { Stone(b, {260.f, 300.f, 330.f}, 70u + static_cast<uint32_t>(i), Mat::Rock, {520.f - 90.f * static_cast<float>(i % 3), -900.f + 360.f * static_cast<float>(i), 60.f + 160.f * static_cast<float>(i % 3)}, 9, 6, false); }
}
void ToriiPiece(B& b)
{
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodRed, {0.f, s * 260.f, -80.f}, {0.f, s * 236.f, 520.f}, 24.f, 20.f, 10, true); b.Tube(Mat::StoneDark, {0.f, s * 262.f, -60.f}, {0.f, s * 260.f, 50.f}, 34.f, 30.f, 10); }
	b.Box(Mat::WoodRed, {0.f, 0.f, 440.f}, {12.f, 300.f, 16.f}, {}, true, ST_Beam);
	b.Box(Mat::WoodRed, {0.f, 0.f, 530.f}, {24.f, 370.f, 18.f}, {}, true, ST_Rough);
	b.Box(Mat::RoofTile, {0.f, 0.f, 558.f}, {36.f, 390.f, 9.f}, {}, false);
	b.Tube(Mat::Rope, {14.f, -230.f, 420.f}, {14.f, 230.f, 420.f}, 11.f, 11.f, 8);
}
/** The seated colossus with a planted sword, seen across the river in the first reference. 60 m. */
void StatuePiece(B& b)
{
	const Mat m = Mat::StoneMoss, d = Mat::Rock;
	b.Box(d, {0.f, 0.f, 200.f - kDeep}, {1700.f, 1900.f, 400.f + kDeep}, {}, true, ST_Rough);
	b.Box(m, {-300.f, 0.f, 1100.f}, {1000.f, 1250.f, 520.f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f})
	{
		b.Tube(m, {-200.f, s * 700.f, 1500.f}, {1150.f, s * 760.f, 1450.f}, 420.f, 340.f, 10, true, true, ST_Rough);
		b.Tube(m, {1150.f, s * 760.f, 1500.f}, {1100.f, s * 760.f, 500.f}, 330.f, 360.f, 10, true, true, ST_Rough);
		b.Tube(m, {-250.f, s * 1080.f, 3650.f}, {250.f, s * 1050.f, 2500.f}, 330.f, 250.f, 10, true, true, ST_Rough);
		b.Tube(m, {250.f, s * 1050.f, 2550.f}, {1150.f, s * 260.f, 2500.f}, 240.f, 170.f, 10, true, true, ST_Rough);
		b.Ball(m, {-250.f, s * 1050.f, 3650.f}, {380.f, 380.f, 340.f}, 12, 8);
		b.Ball(m, {1210.f, s * 170.f, 2520.f}, {190.f, 210.f, 170.f}, 10, 7);
	}
	b.Lathe(m, {-300.f, 0.f, 1500.f}, {{980.f, 0.f}, {900.f, 700.f}, {960.f, 1500.f}, {900.f, 2100.f}, {420.f, 2450.f}, {300.f, 2650.f}}, 16);
	b.SolidHull({{500.f, -800.f, 1500.f}, {500.f, 800.f, 1500.f}, {-1100.f, -800.f, 1500.f}, {-1100.f, 800.f, 1500.f}, {350.f, -900.f, 3700.f}, {350.f, 900.f, 3700.f}, {-950.f, -900.f, 3700.f}, {-950.f, 900.f, 3700.f}}, ST_Rough);
	b.Ball(m, {-160.f, 0.f, 4550.f}, {430.f, 400.f, 540.f}, 16, 12);
	b.SolidBox({-160.f, 0.f, 4500.f}, {330.f, 310.f, 450.f}, {}, ST_Rough);
	b.Ball(d, {-300.f, 0.f, 4850.f}, {480.f, 460.f, 380.f}, 14, 8);
	b.Box(d, {270.f, 0.f, 4660.f}, {40.f, 250.f, 34.f}, {}, false); // brow
	b.Box(d, {262.f, 0.f, 4520.f}, {50.f, 46.f, 110.f}, {}, false);
	b.Tube(d, {-560.f, 0.f, 5000.f}, {-760.f, 0.f, 5350.f}, 200.f, 120.f, 10);
	// The planted sword.
	b.Box(m, {1330.f, 0.f, 1400.f}, {60.f, 150.f, 1150.f}, {}, true, ST_Rough);
	b.Box(m, {1330.f, 0.f, 2590.f}, {110.f, 420.f, 60.f}, {}, true, ST_Rough);
	b.Tube(m, {1330.f, 0.f, 2600.f}, {1330.f, 0.f, 3250.f}, 80.f, 90.f, 10, true, true, ST_Rough);
}
void WaterfallPiece(B& b)
{
	for (int i = 0; i < 5; ++i)
	{
		const float y = -300.f + 150.f * static_cast<float>(i), x = 20.f * static_cast<float>(i % 2);
		b.Quad(Mat::Water, {x, y - 85.f, 0.f}, {x, y + 85.f, 0.f}, {x + 220.f, y + 105.f, -3000.f}, {x + 220.f, y - 105.f, -3000.f}, {1.f, 0.f, 0.f});
	}
	for (int i = 0; i < 6; ++i) { b.Ball(Mat::Snow, {240.f + 40.f * static_cast<float>(i % 2), -330.f + 130.f * static_cast<float>(i), -2980.f}, {120.f, 110.f, 70.f}, 8, 5); }
}
void WaterSheet(B& b) { b.Quad(Mat::Water, {-6400.f, -6400.f, 0.f}, {6400.f, -6400.f, 0.f}, {6400.f, 6400.f, 0.f}, {-6400.f, 6400.f, 0.f}, {0.f, 0.f, 1.f}); }
void LavaSheet(B& b) { b.Quad(Mat::Lava, {-500.f, -500.f, 0.f}, {500.f, -500.f, 0.f}, {500.f, 500.f, 0.f}, {-500.f, 500.f, 0.f}, {0.f, 0.f, 1.f}); }
/** Hull with a deck and one battened sail. `heel` tilts the wrecks. */
void JunkOf(B& b, bool wreck)
{
	const Rot r{wreck ? 7.f : 0.f, 0.f, wreck ? 13.f : 0.f};
	const Mat3 m = Mat3::From(r);
	const float L = 1150.f, W = 330.f;
	const auto P = [&](float x, float y, float z) { return m.Apply({x, y, z}); };
	std::vector<Vec3> grid;
	const int cols = 13, rows = 6;
	for (int j = 0; j < rows; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float a = 2.f * kPi * static_cast<float>(i % (cols - 1)) / static_cast<float>(cols - 1), d = static_cast<float>(j) / static_cast<float>(rows - 1);
			const float cx = std::cos(a), cy = std::sin(a), keel = 1.f - 0.62f * d * d;
			grid.push_back(P(cx * L * (1.f - 0.2f * d), cy * W * keel * (1.f - 0.25f * cx * cx), 170.f + 150.f * cx * cx - d * (330.f + 150.f * cx * cx)));
		}
	}
	b.Smoothed(Mat::WoodDark, grid, cols, rows, P(0.f, 0.f, 0.f));
	b.Box(Mat::WoodDark, P(0.f, 0.f, 140.f), {900.f, 262.f, 12.f}, r);
	b.SolidHull({P(-980.f, -200.f, 128.f), P(-980.f, 200.f, 128.f), P(980.f, -200.f, 128.f), P(980.f, 200.f, 128.f), P(-700.f, -160.f, -140.f), P(-700.f, 160.f, -140.f), P(700.f, -160.f, -140.f), P(700.f, 160.f, -140.f)}, ST_Rough);
	b.Box(Mat::WoodRed, P(-640.f, 0.f, 270.f), {190.f, 210.f, 120.f}, r, true, ST_Rough);
	b.Tube(Mat::WoodDark, P(120.f, 0.f, 150.f), P(120.f, 0.f, 1500.f), 24.f, 14.f, 8, true, true, ST_Rough);
	std::vector<Vec3> sail;
	for (int i = 0; i <= 7; ++i) { const float t = static_cast<float>(i) / 7.f; sail.push_back(P(150.f + 60.f * std::sin(t * kPi), 0.f, Lerp(1420.f, 420.f, t))); if (wreck && i > 4) { break; } }
	b.Cloth(Mat::Sail, sail, m.y, 760.f);
	for (const Vec3& s : sail) { b.Tube(Mat::WoodDark, s - m.y * 390.f, s + m.y * 390.f, 6.f, 6.f, 5); }
	b.SolidBox(P(120.f, 0.f, 1430.f), {14.f, 380.f, 10.f}, r, ST_Beam);
	if (!wreck) { b.Lantern(P(-860.f, 0.f, 470.f), 2.f); b.Lantern(P(900.f, 0.f, 440.f), 1.6f); }
}
void ArchRuin(B& b)
{
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::StoneMoss, {0.f, s * 420.f, 400.f - kDeep * 0.5f}, {110.f, 120.f, 400.f + kDeep * 0.5f}, {}, true, ST_Rough); }
	b.Box(Mat::StoneMoss, {0.f, -80.f, 850.f}, {116.f, 460.f, 60.f}, {}, true, ST_Rough);
	b.Box(Mat::StoneMoss, {30.f, 460.f, 30.f}, {90.f, 130.f, 60.f}, {12.f, 30.f, 8.f});
}
void TowerRuin(B& b)
{
	b.Box(Mat::StoneMoss, {0.f, 0.f, 500.f - kDeep * 0.5f}, {420.f, 420.f, 500.f + kDeep * 0.5f}, {}, true, ST_Rough);
	b.Box(Mat::StoneDark, {0.f, 0.f, 660.f}, {452.f, 452.f, 16.f}, {}, true, ST_Rough);
	b.Box(Mat::StoneMoss, {-140.f, 0.f, 1260.f}, {250.f, 400.f, 270.f}, {}, true, ST_Rough);
	b.Box(Mat::StoneMoss, {-250.f, 140.f, 1650.f}, {130.f, 240.f, 130.f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::Stone, {260.f, s * 330.f, 1050.f}, {70.f, 60.f, 50.f}); }
}
void TorchPiece(B& b)
{
	b.Tube(Mat::StoneDark, {0.f, 0.f, -40.f}, {0.f, 0.f, 120.f}, 26.f, 18.f, 8, true);
	b.Lathe(Mat::Bronze, {0.f, 0.f, 120.f}, {{16.f, 0.f}, {44.f, 26.f}, {48.f, 44.f}, {40.f, 40.f}}, 12);
	b.Lathe(Mat::LanternGlow, {0.f, 0.f, 150.f}, {{30.f, 0.f}, {34.f, 20.f}, {20.f, 60.f}, {8.f, 100.f}, {0.5f, 130.f}}, 8);
}
void Bollard(B& b) { b.Tube(Mat::WoodDark, {0.f, 0.f, -60.f}, {0.f, 0.f, 76.f}, 16.f, 15.f, 8, true); b.Tube(Mat::Rope, {0.f, 0.f, 44.f}, {0.f, 0.f, 62.f}, 20.f, 20.f, 8); }
void FurnacePiece(B& b)
{
	Plinth(b, 640.f, 640.f, 60.f, Mat::Basalt);
	b.Lathe(Mat::StoneDark, {0.f, 0.f, 60.f}, {{560.f, 0.f}, {540.f, 300.f}, {440.f, 700.f}, {330.f, 1000.f}, {300.f, 1500.f}, {330.f, 1560.f}}, 18);
	std::vector<Vec3> lo, hi;
	for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(60.f * static_cast<float>(i)); lo.push_back(d * 555.f + Vec3(0.f, 0.f, 60.f)); lo.push_back(d * 430.f + Vec3(0.f, 0.f, 760.f)); hi.push_back(d * 430.f + Vec3(0.f, 0.f, 760.f)); hi.push_back(d * 310.f + Vec3(0.f, 0.f, 1620.f)); }
	b.SolidHull(lo, ST_Rough); b.SolidHull(hi, ST_Rough);
	for (int i = 0; i < 4; ++i) { const float z = 380.f + 300.f * static_cast<float>(i), r = i == 0 ? 556.f : i == 1 ? 480.f : i == 2 ? 370.f : 344.f; b.Tube(Mat::Bronze, {0.f, 0.f, z}, {0.f, 0.f, z + 26.f}, r, r, 18); b.SolidBox({0.f, 0.f, z + 13.f}, {r * 0.86f, r * 0.86f, 13.f}, {}, ST_Rough); }
	b.Box(Mat::Lava, {552.f, 0.f, 210.f}, {16.f, 130.f, 120.f}, {}, false);
	b.Box(Mat::Basalt, {566.f, 0.f, 350.f}, {30.f, 180.f, 26.f}, {}, false);
}
void ChimneyPiece(B& b)
{
	b.Tube(Mat::StoneDark, {0.f, 0.f, -kDeep}, {0.f, 0.f, 2200.f}, 190.f, 120.f, 12, true, true, ST_Rough);
	for (int i = 0; i < 6; ++i) { const float z = 300.f + 350.f * static_cast<float>(i), r = Lerp(190.f, 120.f, (z + kDeep) / (2200.f + kDeep)) + 14.f; b.Tube(Mat::Bronze, {0.f, 0.f, z}, {0.f, 0.f, z + 24.f}, r, r, 12); }
	b.Tube(Mat::Lava, {0.f, 0.f, 2201.f}, {0.f, 0.f, 2206.f}, 100.f, 100.f, 12);
}
void RailPiece(B& b) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::Steel, {0.f, s * 60.f, 10.f}, {500.f, 5.f, 8.f}, {}, false); } for (int i = 0; i < 8; ++i) { b.Box(Mat::WoodDark, {-440.f + 125.f * static_cast<float>(i), 0.f, 0.f}, {14.f, 90.f, 8.f}, {}, false); } }
void MirrorFloor(B& b)
{
	b.Box(Mat::Mirror, {0.f, 0.f, -20.f}, {1700.f, 1700.f, 22.f}, {}, true, ST_Mirror | ST_NoClimb);
	for (int i = 0; i < 12; ++i) { const Vec3 p = YawDir(30.f * static_cast<float>(i)) * 1500.f; b.Box(Mat::StoneDark, p + Vec3(0.f, 0.f, 260.f), {24.f, 60.f, 260.f}, {0.f, 30.f * static_cast<float>(i), 0.f}); b.Box(Mat::Mirror, p - Norm(p) * 26.f + Vec3(0.f, 0.f, 260.f), {3.f, 48.f, 220.f}, {0.f, 30.f * static_cast<float>(i), 0.f}, false); }
}
void ShrinePiece(B& b)
{
	b.Tube(Mat::StoneMoss, {0.f, 0.f, -200.f}, {0.f, 0.f, 20.f}, 330.f, 300.f, 8, true);
	b.Tube(Mat::Stone, {0.f, 0.f, 20.f}, {0.f, 0.f, 44.f}, 210.f, 200.f, 8, true);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodRed, {-120.f, s * 130.f, 40.f}, {-120.f, s * 120.f, 400.f}, 13.f, 11.f, 8, true); }
	b.Box(Mat::WoodRed, {-120.f, 0.f, 360.f}, {8.f, 160.f, 10.f}, {}, false);
	b.Box(Mat::RoofTile, {-120.f, 0.f, 412.f}, {40.f, 200.f, 12.f}, {}, false);
	b.Lathe(Mat::Bronze, {-120.f, 0.f, 190.f}, {{64.f, 0.f}, {60.f, 16.f}, {50.f, 60.f}, {38.f, 104.f}, {10.f, 122.f}, {4.f, 170.f}}, 16);
	b.Lathe(Mat::SpiritCyan, {60.f, 0.f, 46.f}, {{26.f, 0.f}, {30.f, 20.f}, {14.f, 60.f}, {0.5f, 90.f}}, 8);
	b.Lathe(Mat::StoneDark, {60.f, 0.f, 40.f}, {{42.f, 0.f}, {46.f, 14.f}, {38.f, 18.f}}, 12);
}
void HiddenShrine(B& b)
{
	b.Tube(Mat::StoneMoss, {0.f, 0.f, -40.f}, {0.f, 0.f, 14.f}, 70.f, 64.f, 7, true);
	b.Box(Mat::StoneMoss, {-14.f, 0.f, 60.f}, {22.f, 34.f, 48.f});
	b.Box(Mat::RoofTile, {-14.f, 0.f, 116.f}, {36.f, 50.f, 7.f}, {}, false);
	b.Ball(Mat::SpiritGold, {24.f, 0.f, 44.f}, {11.f, 11.f, 14.f}, 8, 6);
}
void LookoutPiece(B& b)
{
	b.Box(Mat::StoneMoss, {0.f, 0.f, 10.f - 100.f}, {240.f, 240.f, 110.f}, {}, true, ST_Rough);
	b.Tube(Mat::WoodDark, {0.f, -90.f, 20.f}, {0.f, -90.f, 330.f}, 9.f, 8.f, 8, true);
	b.Cloth(Mat::ClothTeal, {{0.f, -90.f, 322.f}, {60.f, -88.f, 300.f}, {130.f, -90.f, 310.f}, {200.f, -84.f, 286.f}}, {0.f, 0.f, 1.f}, 46.f);
	b.Tube(Mat::Bronze, {30.f, 50.f, 20.f}, {30.f, 50.f, 110.f}, 6.f, 6.f, 6);
	b.Tube(Mat::Bronze, {-10.f, 50.f, 104.f}, {80.f, 50.f, 128.f}, 11.f, 15.f, 10);
}
void RegionBell(B& b)
{
	b.Box(Mat::StoneMoss, {0.f, 0.f, 20.f - 160.f}, {420.f, 420.f, 180.f}, {}, true, ST_Rough);
	for (const float x : {-1.f, 1.f}) { for (const float y : {-1.f, 1.f}) { b.Tube(Mat::WoodRed, {x * 270.f, y * 270.f, 40.f}, {x * 240.f, y * 240.f, 660.f}, 24.f, 20.f, 8, true, true, ST_Rough); } }
	b.Box(Mat::WoodDark, {0.f, 0.f, 620.f}, {260.f, 16.f, 18.f}, {}, false);
	b.Lathe(Mat::Bronze, {0.f, 0.f, 230.f}, {{170.f, 0.f}, {164.f, 34.f}, {136.f, 140.f}, {122.f, 250.f}, {96.f, 320.f}, {30.f, 352.f}, {10.f, 390.f}}, 22);
	b.SolidBox({0.f, 0.f, 410.f}, {110.f, 110.f, 175.f});
	b.Roof({0.f, 0.f, 660.f}, 430.f, 430.f, 300.f, 30.f, 60.f);
}
/** Floating rock with a level top. Top is at the origin. */
void IslandPiece(B& b)
{
	std::vector<Vec3> grid;
	const int cols = 17, rows = 7;
	for (int j = 0; j < rows; ++j)
	{
		const float d = static_cast<float>(j) / static_cast<float>(rows - 1), rad = 1000.f * std::pow(1.f - d, 0.62f) + 6.f;
		for (int i = 0; i < cols; ++i) { const Vec3 p = YawDir(360.f * static_cast<float>(i % (cols - 1)) / static_cast<float>(cols - 1)) * (rad * (j == 0 ? 1.f : 0.8f + 0.42f * Hash2(i % (cols - 1), j, 5u))); grid.push_back({p.x, p.y, -1500.f * d * (0.86f + 0.2f * Hash2(i % (cols - 1), j, 8u))}); }
	}
	b.Smoothed(Mat::Rock, grid, cols, rows, {0.f, 0.f, -400.f});
	for (int i = 0; i + 1 < cols; ++i) { b.Tri(Mat::Cobble, {}, grid[static_cast<size_t>(i)], grid[static_cast<size_t>(i + 1)], {0.f, 0.f, 1.f}); }
	std::vector<Vec3> pts;
	for (int i = 0; i < 8; ++i) { pts.push_back(YawDir(45.f * static_cast<float>(i)) * 1000.f); pts.push_back(YawDir(45.f * static_cast<float>(i)) * 760.f + Vec3(0.f, 0.f, -620.f)); }
	b.SolidHull(pts, ST_Rough);
}
void ColumnPiece(B& b)
{
	b.Box(Mat::Stone, {0.f, 0.f, 15.f - 60.f}, {90.f, 90.f, 75.f}, {}, false);
	b.Tube(Mat::Stone, {0.f, 0.f, -80.f}, {0.f, 0.f, 700.f}, 62.f, 54.f, 12, true, true, ST_Rough);
	b.Box(Mat::Stone, {0.f, 0.f, 716.f}, {86.f, 86.f, 18.f}, {}, true, ST_Rough);
}
void SlabPiece(B& b) { b.Box(Mat::Stone, {0.f, 0.f, -20.f}, {200.f, 200.f, 20.f}, {}, true, ST_Rough); b.Box(Mat::SpiritCyan, {0.f, 0.f, -44.f}, {120.f, 120.f, 3.f}, {}, false); }
/** Aqueduct bay, 40 m along X with its channel at 30 m. */
void AqueductPiece(B& b)
{
	b.Box(Mat::StoneMoss, {-1700.f, 0.f, 1300.f - kDeep}, {300.f, 260.f, 1300.f + kDeep}, {}, true, ST_Rough);
	b.Box(Mat::Stone, {-1700.f, 0.f, 1500.f}, {340.f, 300.f, 40.f}, {}, true, ST_Rough);
	b.Box(Mat::Stone, {0.f, 0.f, 2830.f}, {2000.f, 260.f, 130.f}, {}, true, ST_Rough);
	b.Box(Mat::Stone, {-1700.f, 0.f, 2660.f}, {300.f, 260.f, 60.f}, {}, false);
	for (int i = 0; i < 12; ++i)
	{
		const float a0 = kPi * static_cast<float>(i) / 12.f, a1 = kPi * static_cast<float>(i + 1) / 12.f;
		const auto P = [](float a) { return Vec3(300.f + std::cos(a) * 1700.f, 0.f, 1600.f + std::sin(a) * 1060.f); };
		const Vec3 p0 = P(a0), p1 = P(a1);
		for (const float s : {-1.f, 1.f}) { b.Quad(Mat::StoneMoss, {p0.x, s * 258.f, p0.z}, {p1.x, s * 258.f, p1.z}, {p1.x, s * 258.f, 2705.f}, {p0.x, s * 258.f, 2705.f}, {0.f, s, 0.f}); }
		b.Quad(Mat::StoneDark, {p0.x, -258.f, p0.z}, {p0.x, 258.f, p0.z}, {p1.x, 258.f, p1.z}, {p1.x, -258.f, p1.z}, {300.f - p0.x, 0.f, -400.f});
	}
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::Stone, {0.f, s * 236.f, 2996.f}, {2000.f, 24.f, 36.f}, {}, true, ST_Rough); }
}
void MonasteryPiece(B& b)
{
	Hall(b);
	for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Snow, {0.f, s * 900.f, 60.f}, {1100.f, 330.f, 260.f}, 14, 8); }
	b.Ball(Mat::Snow, {-1150.f, 0.f, 60.f}, {380.f, 800.f, 330.f}, 14, 8);
	b.Box(Mat::Snow, {0.f, 0.f, 1306.f}, {580.f, 60.f, 12.f}, {}, false);
}
void SnowDrift(B& b) { b.Ball(Mat::Snow, {0.f, 0.f, -20.f}, {330.f, 260.f, 120.f}, 14, 8); b.SolidHull({{-240.f, 0.f, -60.f}, {240.f, 0.f, -60.f}, {0.f, 190.f, -60.f}, {0.f, -190.f, -60.f}, {-110.f, 0.f, 72.f}, {110.f, 0.f, 72.f}, {0.f, 90.f, 72.f}, {0.f, -90.f, 72.f}}); }
void ArenaStone(B& b)
{
	b.Tube(Mat::Cobble, {0.f, 0.f, -300.f}, {0.f, 0.f, 0.f}, 1720.f, 1700.f, 24);
	std::vector<Vec3> pts;
	for (int i = 0; i < 10; ++i) { pts.push_back(YawDir(36.f * static_cast<float>(i)) * 1700.f); pts.push_back(YawDir(36.f * static_cast<float>(i)) * 1700.f + Vec3(0.f, 0.f, -300.f)); }
	b.SolidHull(pts, ST_Rough);
	b.Tube(Mat::Bronze, {0.f, 0.f, -1.f}, {0.f, 0.f, 1.5f}, 300.f, 300.f, 32);
	b.Tube(Mat::StoneDark, {0.f, 0.f, 1.f}, {0.f, 0.f, 2.5f}, 260.f, 260.f, 32);
}
void ArenaDeck(B& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, -20.f}, {1700.f, 1700.f, 22.f});
	for (int i = 0; i < 5; ++i) { for (int k = 0; k < 5; ++k) { b.Tube(Mat::WoodDark, {-1500.f + 750.f * static_cast<float>(i), -1500.f + 750.f * static_cast<float>(k), -900.f}, {-1500.f + 750.f * static_cast<float>(i), -1500.f + 750.f * static_cast<float>(k), -20.f}, 24.f, 22.f, 7); } }
	for (int i = 0; i < 16; ++i) { const float t = -1700.f + 226.6f * static_cast<float>(i); for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodDark, {t, s * 1690.f, -40.f}, {t, s * 1690.f, 60.f}, 12.f, 11.f, 6); } }
}
/** The ferry for the dead: a broad lit barge with a pavilion. */
void FerryPiece(B& b)
{
	std::vector<Vec3> grid;
	const int cols = 17, rows = 5;
	for (int j = 0; j < rows; ++j) { for (int i = 0; i < cols; ++i) { const float a = 2.f * kPi * static_cast<float>(i % 16) / 16.f, d = static_cast<float>(j) / 4.f, cx = std::cos(a), cy = std::sin(a); grid.push_back({cx * 900.f * (1.f - 0.16f * d), Clamp(cy * 1.5f, -1.f, 1.f) * 270.f * (1.f - 0.3f * d) * (1.f - 0.3f * cx * cx), 90.f + 170.f * cx * cx * cx * cx - d * (200.f + 170.f * cx * cx * cx * cx)}); } }
	b.Smoothed(Mat::WoodDark, grid, cols, rows, {});
	b.Box(Mat::WoodRed, {0.f, 0.f, 66.f}, {720.f, 236.f, 10.f}, {}, true, ST_Rough);
	b.SolidBox({0.f, 0.f, -20.f}, {760.f, 236.f, 80.f}, {}, ST_Rough);
	for (const float x : {-300.f, 0.f, 300.f}) { for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodRed, {x, s * 180.f, 76.f}, {x, s * 180.f, 330.f}, 9.f, 9.f, 8, true); b.Lantern({x + 40.f, s * 214.f, 320.f}, 1.1f); } }
	b.Roof({0.f, 0.f, 330.f}, 460.f, 290.f, 170.f, 260.f, 44.f);
	b.Tube(Mat::WoodDark, {-820.f, 0.f, 240.f}, {-860.f, 0.f, 560.f}, 12.f, 9.f, 7); b.Lantern({-850.f, 0.f, 540.f}, 1.8f);
	b.Tube(Mat::WoodDark, {830.f, 0.f, 240.f}, {880.f, 0.f, 520.f}, 12.f, 9.f, 7); b.Lantern({870.f, 0.f, 500.f}, 1.8f);
}
/** Canal and river edging, 8 m along Y, water side towards +X. */
void QuayPiece(B& b)
{
	b.Box(Mat::Stone, {-50.f, 0.f, 8.f - 260.f}, {50.f, 402.f, 260.f}, {}, true, ST_Rough);
	b.Box(Mat::StoneDark, {2.f, 0.f, -150.f}, {8.f, 402.f, 120.f}, {}, false);
}
/** A big retaining block for stepped cities. Top at the origin, 20 m square, 9 m deep. */
void TerracePiece(B& b)
{
	b.Box(Mat::StoneDark, {0.f, 0.f, -450.f}, {1000.f, 1000.f, 450.f}, {}, true, ST_Rough);
	b.Box(Mat::Basalt, {0.f, 0.f, -20.f}, {1016.f, 1016.f, 18.f}, {}, false);
	for (int i = 0; i < 4; ++i) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::Basalt, {s * 1004.f, -750.f + 500.f * static_cast<float>(i), -450.f}, {20.f, 40.f, 440.f}, {}, false); b.Box(Mat::Basalt, {-750.f + 500.f * static_cast<float>(i), s * 1004.f, -450.f}, {40.f, 20.f, 440.f}, {}, false); } }
}
void WinchPiece(B& b)
{
	b.Box(Mat::StoneMoss, {0.f, 0.f, 10.f}, {110.f, 90.f, 30.f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {0.f, s * 66.f, 90.f}, {14.f, 10.f, 66.f}); }
	b.Tube(Mat::WoodDark, {0.f, -90.f, 120.f}, {0.f, 90.f, 120.f}, 22.f, 22.f, 10);
	b.Tube(Mat::Rope, {0.f, -40.f, 120.f}, {0.f, 40.f, 120.f}, 30.f, 30.f, 12);
	for (int i = 0; i < 4; ++i) { const float a = 90.f * static_cast<float>(i) * kDeg; b.Tube(Mat::Bronze, {0.f, 92.f, 120.f}, {std::cos(a) * 62.f, 92.f, 120.f + std::sin(a) * 62.f}, 5.f, 5.f, 6); }
}
void LampOf(B& b, bool lit)
{
	b.Tube(Mat::StoneDark, {0.f, 0.f, -60.f}, {0.f, 0.f, 190.f}, 34.f, 24.f, 8, true);
	b.Lathe(Mat::Bronze, {0.f, 0.f, 190.f}, {{18.f, 0.f}, {52.f, 22.f}, {56.f, 40.f}, {48.f, 36.f}}, 12);
	if (lit) { b.Lathe(Mat::LanternGlow, {0.f, 0.f, 220.f}, {{36.f, 0.f}, {42.f, 26.f}, {24.f, 80.f}, {8.f, 130.f}, {0.5f, 170.f}}, 9); }
	else { b.Lathe(Mat::Ink, {0.f, 0.f, 214.f}, {{44.f, 0.f}, {30.f, 14.f}, {0.5f, 22.f}}, 9); }
}
void SealPiece(B& b)
{
	b.Box(Mat::SpiritViolet, {0.f, 0.f, 400.f}, {4.f, 460.f, 400.f}, {}, false);
	b.SolidBox({0.f, 0.f, 500.f}, {20.f, 900.f, 520.f}, {}, ST_NoClimb);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::StoneDark, {0.f, s * 480.f, -20.f}, {0.f, s * 480.f, 860.f}, 60.f, 44.f, 8, true); }
	for (int i = 0; i < 5; ++i) { b.Lathe(Mat::Bronze, {0.f, -360.f + 180.f * static_cast<float>(i), 800.f}, {{40.f, 0.f}, {36.f, 14.f}, {28.f, 50.f}, {6.f, 74.f}}, 12); }
}
} // namespace

const KitMesh& GetPiece(Piece p)
{
	static KitMesh kit[kPieces];
	static bool ready = false;
	if (!ready)
	{
		ready = true;
		const auto Put = [](Piece q, const char* id, const std::function<void(B&)>& make)
		{
			B b;
			make(b);
			KitMesh& k = kit[static_cast<int>(q)];
			k.id = id;
			k.parts = std::move(b.parts);
			k.solids = std::move(b.solids);
			k.lo = {1e9f, 1e9f, 1e9f};
			k.hi = {-1e9f, -1e9f, -1e9f};
			for (const MeshPart& m : k.parts)
			{
				for (const Vec3& v : m.pos)
				{
					k.lo = {std::min(k.lo.x, v.x), std::min(k.lo.y, v.y), std::min(k.lo.z, v.z)};
					k.hi = {std::max(k.hi.x, v.x), std::max(k.hi.y, v.y), std::max(k.hi.z, v.z)};
				}
			}
		};
		Put(Piece::HouseLow, "HouseLow", HouseLow); Put(Piece::HouseTall, "HouseTall", HouseTall); Put(Piece::HouseTower, "HouseTower", HouseTower);
		Put(Piece::TeaHouse, "TeaHouse", TeaHouse); Put(Piece::Hall, "Hall", Hall);
		Put(Piece::Stall, "Stall", [](B& b) { StallOf(b, Mat::ClothCream); }); Put(Piece::StallBlue, "StallBlue", [](B& b) { StallOf(b, Mat::ClothBlue); });
		Put(Piece::BellTower, "BellTower", BellTower); Put(Piece::Pagoda, "Pagoda", Pagoda); Put(Piece::GateWall, "GateWall", GateWall); Put(Piece::GateArch, "GateArch", GateArch);
		Put(Piece::Pier, "Pier", PierPiece); Put(Piece::Bridge, "Bridge", BridgePiece); Put(Piece::BridgeSpan, "BridgeSpan", BridgeSpan);
		Put(Piece::Wall, "Wall", WallPiece); Put(Piece::Stairs, "Stairs", StairsPiece); Put(Piece::LanternPost, "LanternPost", LanternPost); Put(Piece::Banner, "Banner", BannerPiece);
		Put(Piece::Rope, "Rope", RopePiece); Put(Piece::BeamPole, "BeamPole", BeamPole); Put(Piece::BellAnchor, "BellAnchor", BellAnchor);
		Put(Piece::Crate, "Crate", Crate); Put(Piece::Barrel, "Barrel", Barrel); Put(Piece::Fence, "Fence", FencePiece); Put(Piece::Cart, "Cart", Cart);
		Put(Piece::Cedar, "Cedar", [](B& b) { Tree(b, 1900.f, 420.f, 13, Mat::Leaf); }); Put(Piece::CedarSmall, "CedarSmall", [](B& b) { Tree(b, 850.f, 230.f, 9, Mat::Leaf); });
		Put(Piece::Maple, "Maple", MapleTree); Put(Piece::DeadTree, "DeadTree", DeadTreePiece);
		Put(Piece::Rock, "Rock", [](B& b) { Stone(b, {130.f, 105.f, 90.f}, 3u, Mat::Rock); }); Put(Piece::Cliff, "Cliff", CliffPiece);
		Put(Piece::Boulder, "Boulder", [](B& b) { Stone(b, {420.f, 360.f, 330.f}, 17u, Mat::Rock, {}, 16, 10); });
		Put(Piece::Torii, "Torii", ToriiPiece); Put(Piece::Statue, "Statue", StatuePiece); Put(Piece::Waterfall, "Waterfall", WaterfallPiece); Put(Piece::WaterSheet, "WaterSheet", WaterSheet);
		Put(Piece::Junk, "Junk", [](B& b) { JunkOf(b, false); }); Put(Piece::JunkWreck, "JunkWreck", [](B& b) { JunkOf(b, true); });
		Put(Piece::ArchRuin, "ArchRuin", ArchRuin); Put(Piece::TowerRuin, "TowerRuin", TowerRuin); Put(Piece::Torch, "Torch", TorchPiece); Put(Piece::Bollard, "Bollard", Bollard);
		Put(Piece::Furnace, "Furnace", FurnacePiece); Put(Piece::Chimney, "Chimney", ChimneyPiece); Put(Piece::Rail, "Rail", RailPiece); Put(Piece::LavaSheet, "LavaSheet", LavaSheet);
		Put(Piece::MirrorFloor, "MirrorFloor", MirrorFloor); Put(Piece::Shrine, "Shrine", ShrinePiece); Put(Piece::HiddenShrine, "HiddenShrine", HiddenShrine);
		Put(Piece::Lookout, "Lookout", LookoutPiece); Put(Piece::RegionBell, "RegionBell", RegionBell); Put(Piece::Island, "Island", IslandPiece); Put(Piece::Column, "Column", ColumnPiece);
		Put(Piece::Slab, "Slab", SlabPiece); Put(Piece::Aqueduct, "Aqueduct", AqueductPiece); Put(Piece::Monastery, "Monastery", MonasteryPiece); Put(Piece::SnowDrift, "SnowDrift", SnowDrift);
		Put(Piece::ArenaStone, "ArenaStone", ArenaStone); Put(Piece::ArenaDeck, "ArenaDeck", ArenaDeck); Put(Piece::Ferry, "Ferry", FerryPiece); Put(Piece::FlatRoofHall, "FlatRoofHall", FlatRoofHall);
		Put(Piece::Quay, "Quay", QuayPiece); Put(Piece::Terrace, "Terrace", TerracePiece); Put(Piece::Winch, "Winch", WinchPiece); Put(Piece::Seal, "Seal", SealPiece);
		Put(Piece::Lamp, "Lamp", [](B& b) { LampOf(b, false); }); Put(Piece::LampLit, "LampLit", [](B& b) { LampOf(b, true); });
	}
	return kit[static_cast<int>(p)];
}
} // namespace ab
