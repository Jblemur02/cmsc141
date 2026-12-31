#pragma once
// Saves the game, loads it, and saves it again. Both texts have to be the same, and if they are not, this says where they part.
#include "ab/Game.h"
#include <cstdio>
#include <string>

inline bool SavesBack(ab::Game& g)
{
	const std::string t = g.SaveText(); std::string e;
	if (!g.LoadGame(t, "", e)) { std::printf("  the save does not load: %s\n", e.c_str()); return false; }
	const std::string u = g.SaveText();
	if (u == t) { return true; }
	size_t k = std::min(t.find('\n'), u.find('\n')); while (k < t.size() && k < u.size() && t[k] == u[k]) { ++k; }
	k = k > 60 ? k - 60 : 0;
	std::printf("  the save comes back different:\n    %s\n    %s\n", t.substr(k, 160).c_str(), u.substr(k, 160).c_str());
	return false;
}
