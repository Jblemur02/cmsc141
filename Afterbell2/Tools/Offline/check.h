#pragma once
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
static int g_fail = 0, g_pass = 0;
#define CHECK(c) do { if (c) { ++g_pass; } else { ++g_fail; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
#define CHECKM(c, ...) do { if (c) { ++g_pass; } else { ++g_fail; std::printf("FAIL %s:%d  %s  ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
inline int Done(const char* name) { std::printf("%s: %d passed, %d failed\n", name, g_pass, g_fail); return g_fail ? 1 : 0; }
/** A file as it is. Git on Windows may have given a text other line ends, and those are taken out again. */
inline std::string ReadAll(const std::string& p)
{
	std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); std::string t = s.str();
	if (p.ends_with(".json") || p.ends_with(".md") || p.ends_with(".txt")) { std::erase(t, '\r'); }
	return t;
}
