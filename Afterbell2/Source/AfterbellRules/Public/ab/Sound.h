#pragma once
#include "ab/Duel.h"
#include "ab/Going.h"
#include "ab/Stride.h"
#include <string>
#include <string_view>
#include <vector>

namespace ab
{
/** Every sound in the game by name. Tools/Sound makes most of them from recordings (Content/Afterbell/Import/Sounds, credits in Docs/Sounds.md); what it has not made is synthesized here. */
struct SoundDef { std::string id; bool loop = false; };
AFTERBELLRULES_API const std::vector<SoundDef>& Sounds();
AFTERBELLRULES_API int FindSound(std::string_view id);
/** Mono samples in -1..1. The same index always gives the same samples. */
AFTERBELLRULES_API std::vector<float> RenderSound(int index, int rate = 44100);
/** The notes of a tune, one on a line, for instruments outside the engine. The first line holds its length and whether it loops. */
AFTERBELLRULES_API std::string Notation(int index);
/** A complete 16-bit mono WAV file. */
AFTERBELLRULES_API std::string WavBytes(const std::vector<float>& samples, int rate = 44100);

struct Heard { int sound = -1; float volume = 1.f, pitch = 1.f; bool flat = false; };
/** The main sound of an event. */
AFTERBELLRULES_API Heard Hear(const Event& e, const Duel& d);
/** All that sounds together at an event: the main one first, then what a weapon of its own lays over it. Returns how many. */
AFTERBELLRULES_API int Layers(const Event& e, const Duel& d, Heard (&out)[3]);
AFTERBELLRULES_API Heard Hear(const StepEvent& e);
/** One hoof or paw on the ground. */
AFTERBELLRULES_API Heard Hoofbeat(Mount who, Stuff on, float speed, float force = 1.f);
/** One step of somebody on foot. `on` is what lies under the boot, when it is known, and `level` how flat that is (1 is a floor, less is a roof). */
AFTERBELLRULES_API Heard Footfall(Region r, uint32_t floorTags, float speed, bool wet, Stuff on = Stuff::Count, float level = 1.f);
/** The same thing heard as it is played this time: another take of it than the last ones, a shade higher or lower. What has only one take comes back as it was. */
AFTERBELLRULES_API Heard Vary(const Heard& h);
/** Which loops should be playing. */
struct Score { int ambience = -1, music = -1; float ambienceVolume = 1.f, musicVolume = 1.f; };
AFTERBELLRULES_API Score ScoreFor(Region r, bool title, bool bossFight, bool danger, float height);
} // namespace ab
