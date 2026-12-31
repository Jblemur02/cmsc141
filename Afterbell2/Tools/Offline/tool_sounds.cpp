// Writes the whole sound set as WAV files, or with --notes the notes of every sound as text. Usage: tool_sounds <folder> [id prefix] [--notes]
#include "ab/Sound.h"
#include <cstdio>
#include <fstream>
int main(int argc, char** argv)
{
	if (argc < 2) { std::printf("usage: tool_sounds <folder> [prefix]\n"); return 1; }
	size_t total = 0; int n = 0; const bool notes = argc > 2 && std::string(argv[argc - 1]) == "--notes"; const std::string prefix = argc > (notes ? 3 : 2) ? argv[2] : "";
	for (size_t i = 0; i < ab::Sounds().size(); ++i)
	{
		const ab::SoundDef& d = ab::Sounds()[i];
		if (d.id.compare(0, prefix.size(), prefix) != 0) { continue; }
		const std::string w = notes ? ab::Notation(static_cast<int>(i)) : ab::WavBytes(ab::RenderSound(static_cast<int>(i)));
		std::ofstream f(std::string(argv[1]) + "/S_" + d.id + (notes ? ".txt" : ".wav"), std::ios::binary); f.write(w.data(), static_cast<std::streamsize>(w.size()));
		if (!f) { std::printf("cannot write %s\n", d.id.c_str()); return 1; }
		total += w.size(); ++n;
	}
	std::printf("%d sounds, %.1f MB\n", n, static_cast<double>(total) / 1e6);
	return 0;
}
