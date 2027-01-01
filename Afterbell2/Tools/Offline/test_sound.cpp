// The set renders cleanly, loops join, and sounds that must be told apart are apart.
#include "ab/Game.h"
#include "ab/Marks.h"
#include "ab/Sound.h"
#include "check.h"
#include <cmath>
#include <cstdlib>
#include <set>
using namespace ab;
/** Rough brightness from zero crossings, in Hz. */
static float Bright(const std::vector<float>& s, int rate) { int n = 0; const size_t len = std::min(s.size(), static_cast<size_t>(rate / 5)); for (size_t i = 1; i < len; ++i) { n += (s[i] > 0.f) != (s[i - 1] > 0.f); } return static_cast<float>(n) * static_cast<float>(rate) / (2.f * static_cast<float>(len)); }
static float Rms(const std::vector<float>& s) { double e = 0; for (const float v : s) { e += static_cast<double>(v) * v; } return static_cast<float>(std::sqrt(e / static_cast<double>(std::max<size_t>(s.size(), 1)))); }
int main(int argc, char** argv)
{
	const int shard = argc > 1 ? std::atoi(argv[1]) : 0, shards = argc > 2 ? std::atoi(argv[2]) : 1, rate = 22050;
	std::set<std::string> ids;
	for (size_t i = 0; i < Sounds().size(); ++i)
	{
		const SoundDef& d = Sounds()[i];
		CHECKM(ids.insert(d.id).second, "%s", d.id.c_str());
		if (static_cast<int>(i) % shards != shard) { continue; }
		const std::vector<float> s = RenderSound(static_cast<int>(i), rate);
		float peak = 0.f, jump = 0.f; bool finite = true;
		for (size_t k = 0; k < s.size(); ++k) { finite &= std::isfinite(s[k]); peak = std::max(peak, std::fabs(s[k])); if (k) { jump = std::max(jump, std::fabs(s[k] - s[k - 1])); } }
		CHECKM(finite && !s.empty() && peak > 0.1f && peak <= 1.f, "%s peak %.2f", d.id.c_str(), static_cast<double>(peak));
		CHECKM(Rms(s) > 0.004f, "%s is audible (%.4f)", d.id.c_str(), static_cast<double>(Rms(s)));
		if (d.loop) { CHECKM(std::fabs(s.front() - s.back()) <= jump + 1e-4f, "%s seam %.3f", d.id.c_str(), static_cast<double>(std::fabs(s.front() - s.back()))); const size_t n = static_cast<size_t>(rate) / 2; const std::vector<float> a(s.begin(), s.begin() + static_cast<long>(n)), b(s.end() - static_cast<long>(n), s.end()); if (d.id.compare(0, 4, "air_") == 0) { CHECKM(Rms(a) < Rms(b) * 3.f + 0.02f && Rms(b) < Rms(a) * 3.f + 0.02f, "%s does not jump in level", d.id.c_str()); } }
		else { CHECKM(std::fabs(s.back()) < 0.01f, "%s ends in silence", d.id.c_str()); }
	}
	if (shard == 0)
	{
		CHECK(RenderSound(FindSound("parry"), rate) == RenderSound(FindSound("parry"), rate));
		CHECK(RenderSound(-1).empty() && FindSound("no such sound") < 0);
		const std::string w = WavBytes({0.f, 1.f, -1.f}, 44100); CHECK(w.size() == 50 && w.compare(0, 4, "RIFF") == 0 && w.compare(8, 4, "WAVE") == 0);
		// Weapons: same strength, different voice.
		std::set<std::string> families; std::vector<std::pair<std::string, float>> tone;
		for (int i = 0; i < kWeapons; ++i) { const std::string f = GetWeapon(static_cast<Weapon>(i)).sound; CHECKM(FindSound("hit_" + f) >= 0 && FindSound("finish_" + f) >= 0, "%s", f.c_str()); if (families.insert(f).second) { tone.push_back({f, Bright(RenderSound(FindSound("hit_" + f), rate), rate)}); } }
		CHECKM(families.size() >= 11, "%zu", families.size());
		for (size_t i = 0; i < tone.size(); ++i) { for (size_t j = i + 1; j < tone.size(); ++j) { const std::vector<float> a = RenderSound(FindSound("hit_" + tone[i].first), rate), b = RenderSound(FindSound("hit_" + tone[j].first), rate); double ab2 = 0, aa = 0, bb = 0; for (size_t k = 0; k < std::min(a.size(), b.size()); ++k) { ab2 += static_cast<double>(a[k]) * b[k]; aa += static_cast<double>(a[k]) * a[k]; bb += static_cast<double>(b[k]) * b[k]; } CHECKM(std::fabs(ab2) / std::sqrt(aa * bb) < 0.9, "%s and %s sound alike", tone[i].first.c_str(), tone[j].first.c_str()); } }
		// Every warning has a sound, and the unblockable one is its own.
		Duel d; std::set<int> heard;
		for (int c = 1; c <= static_cast<int>(Cue::Stomp); ++c) { Event e{Ev::Telegraph, {}, {}, -1, c, 0.5f, ""}; const Heard h = Hear(e, d); CHECKM(h.sound >= 0 && heard.insert(h.sound).second, "cue %d", c); }
		{ const Heard h = Hear(Event{Ev::Unblockable, {}, {}, -1, 1, 0.5f, ""}, d); CHECK(h.sound >= 0 && heard.insert(h.sound).second); }
		for (int v = 0; v <= static_cast<int>(Ev::Sign); ++v) { const Ev type = static_cast<Ev>(v); if (type == Ev::FightEnd) { continue; } CHECKM(Hear(Event{type, {}, {}, type == Ev::Bolt || type == Ev::Thunder || type == Ev::Bound ? 1 : type == Ev::Omen ? 0 : -1, 1, 1.f, ""}, d).sound >= 0, "event %d is silent", v); } // a first bolt is covered by the thunder, so its jumps are checked. Of lightning in the sky the clap is heard, not the light
		// Signs on the road: whatever can be heard is heard. Tracks and a lantern are for the eye, and thunder has its own event.
		for (int v = 0; v < static_cast<int>(Omen::Count); ++v) { const Omen o = static_cast<Omen>(v); const bool quiet = o == Omen::Tracks || o == Omen::Lantern || o == Omen::Thunder; CHECKM((Hear(Event{Ev::Omen, {}, {}, v, 0, 20.f, ""}, d).sound >= 0) == !quiet, "sign %d", v); }
		// Eight casts and ten uses in the world, each with a voice of its own. A thread that ties nothing is silent.
		{
			std::set<int> casts, works;
			for (int e = 0; e < kElements; ++e) { casts.insert(Hear(Event{Ev::Cast, {}, {}, e, 0, 1.f, ""}, d).sound); }
			for (int m = 0; m < kMarkKinds; ++m) { works.insert(Hear(Event{Ev::Worked, {}, {}, m, 0, 1.f, ""}, d).sound); }
			CHECKM(casts.size() == static_cast<size_t>(kElements) && casts.count(-1) == 0 && works.size() == 9u && works.count(-1) == 0, "%zu casts, %zu uses", casts.size(), works.size()); // bowl and creepers both catch fire
			CHECK(Hear(Event{Ev::Worked, {}, {}, 0, 0, 1.f, "out"}, d).sound >= 0 && !works.count(Hear(Event{Ev::Worked, {}, {}, 0, 0, 1.f, "out"}, d).sound)); // and a bowl put out does neither
			std::set<int> ice; for (int b = 0; b < 3; ++b) { ice.insert(Hear(Event{Ev::Thaw, {}, {}, 0, b, 0.f, ""}, d).sound); } CHECK(ice.size() == 3 && ice.count(-1) == 0);
			CHECK(Hear(Event{Ev::Bound, {}, {}, -1, 0, 0.f, ""}, d).sound < 0);
		}
		for (int v = 0; v < static_cast<int>(Step::Count); ++v) { CHECKM(Hear(StepEvent{static_cast<Step>(v), {}, 0.f}).sound >= 0, "step %d is silent", v); }
		for (int r = 0; r < static_cast<int>(Region::Count); ++r) { for (const bool boss : {false, true}) { for (const bool danger : {false, true}) { const Score s = ScoreFor(static_cast<Region>(r), false, boss, danger, 0.f); CHECK(s.ambience >= 0 && s.music >= 0 && Sounds()[static_cast<size_t>(s.music)].loop); } } for (int k = 0; k < 6; ++k) { CHECK(Footfall(static_cast<Region>(r), 0, 400.f, k > 3).sound >= 0); } }
		CHECK(ScoreFor(Region::Crownreach, true, false, false, 0.f).music == FindSound("title"));
		// Bows and guns: each family lets go with its own voice, each stage of loading is heard, and a shot is the loudest thing on the street.
		std::set<std::pair<int, int>> loosed;
		for (int k = 1; k < kStyles; ++k)
		{
			const Heard h = Hear(Event{Ev::Loose, {}, {}, 0, k, 1.f, ""}, d);
			if (static_cast<Style>(k) == Style::Musket) { CHECKM(h.sound < 0, "%s", "the report and the shot are one sound"); continue; }
			CHECKM(h.sound >= 0 && loosed.insert({h.sound, static_cast<int>(h.pitch * 100.f)}).second, "%s sounds like another family", StyleName(static_cast<Style>(k)));
		}
		std::set<int> stages;
		for (const Weapon w : {Weapon::WatchCrossbow, Weapon::GateMusket}) { for (int i = 0; i < (w == Weapon::GateMusket ? 3 : 2); ++i) { stages.insert(Hear(Event{Ev::Load, {}, {}, static_cast<int>(w), i, 1.f, ""}, d).sound); } }
		CHECKM(stages.size() == 5 && Hear(Event{Ev::Load, {}, {}, static_cast<int>(Weapon::GateMusket), 9, 0.f, "Ready"}, d).sound == FindSound("ready"), "%zu stages", stages.size());
		CHECK(Hear(Event{Ev::Stick, {}, {}, 1, 0, 0.f, ""}, d).sound == FindSound("stick") && Hear(Event{Ev::Stick, {}, {}, 1, 3, 0.f, ""}, d).sound == FindSound("clatter"));
		const auto Loud = [&](const Event& e) { const Heard h = Hear(e, d); std::vector<float> v = RenderSound(h.sound, rate); v.resize(static_cast<size_t>(rate) / 2); return Rms(v) * h.volume; };
		const float shot = Loud({Ev::Report, {}, {}, static_cast<int>(Weapon::GateMusket), 1, 1.f, ""}), bow = Loud({Ev::Loose, {}, {}, 0, static_cast<int>(Style::Bow), 1.f, ""}), blow = Loud({Ev::Hit, {}, {}, 0, 0, 1.f, ""});
		std::printf("  half a second of a musket %.3f, of a bow %.3f, of steel on steel %.3f\n", static_cast<double>(shot), static_cast<double>(bow), static_cast<double>(blow));
		CHECK(shot > bow * 3.f && shot > blow);
		// Mounts: every ground answers in its own voice, paws are not hooves, and each animal has a call of its own.
		std::set<int> calls;
		for (int m = 0; m < kMounts; ++m)
		{
			const Mount who = static_cast<Mount>(m);
			const bool paw = who == Mount::Rill || who == Mount::Veil;
			std::set<std::string> grounds;
			for (int on = 0; on < static_cast<int>(Stuff::Count); ++on)
			{
				const Heard h = Hoofbeat(who, static_cast<Stuff>(on), 900.f);
				CHECKM(h.sound >= 0, "%s is silent on ground %d", GetMount(who).name, on);
				if (h.sound < 0) { continue; }
				std::string id = Sounds()[static_cast<size_t>(h.sound)].id;
				id = id.substr(0, id.size() - 1);                   // without the letter of the take
				grounds.insert(id);
				if (on <= static_cast<int>(Stuff::Soft)) { CHECKM((id.compare(0, 4, "paw_") == 0) == paw, "%s walks on %s", GetMount(who).name, id.c_str()); }
			}
			CHECKM(grounds.size() >= (paw ? 6u : 7u), "%s has %zu grounds", GetMount(who).name, grounds.size());
			const Heard call = Hear(StepEvent{Step::Rear, {}, static_cast<float>(m)});
			CHECKM(call.sound >= 0 && calls.insert(call.sound).second, "%s has no call of its own", GetMount(who).name);
			// Breath tells how hard: the whole part is the animal, the rest the effort.
			const Heard calm = Hear(StepEvent{Step::Breath, {}, static_cast<float>(m) + 0.1f}), blown = Hear(StepEvent{Step::Breath, {}, static_cast<float>(m) + 0.9f});
			CHECKM(calm.sound >= 0 && blown.volume > calm.volume * 2.f, "%s breathes alike at rest and blown", GetMount(who).name);
		}
		CHECK(Hoofbeat(Mount::Veil, Stuff::Soft, 900.f).volume < Hoofbeat(Mount::Sable, Stuff::Soft, 900.f).volume * 0.7f);
		// Heard side by side, the six calls and a hoof and a paw on the same stone differ.
		{
			std::vector<std::string> pairs = {"hoof_a", "paw_hard_a", "hoof_soft_a", "paw_a"};
			for (int m = 0; m < kMounts; ++m) { pairs.push_back(std::string("call_") + GetMount(static_cast<Mount>(m)).id); }
			for (size_t i = 0; i < pairs.size(); ++i)
			{
				for (size_t j = i + 1; j < pairs.size(); ++j)
				{
					const std::vector<float> x = RenderSound(FindSound(pairs[i]), rate), y = RenderSound(FindSound(pairs[j]), rate);
					double xy = 0, xx = 0, yy = 0;
					for (size_t k = 0; k < std::min(x.size(), y.size()); ++k) { xy += static_cast<double>(x[k]) * y[k]; xx += static_cast<double>(x[k]) * x[k]; yy += static_cast<double>(y[k]) * y[k]; }
					CHECKM(xx > 0 && yy > 0 && std::fabs(xy) / std::sqrt(xx * yy) < 0.9, "%s and %s sound alike", pairs[i].c_str(), pairs[j].c_str());
				}
			}
		}
		// Feet have no pattern: no step comes back within four, none is played at the pitch or the loudness of the one before, and a sprint is heard but never shouted.
		{
			std::vector<Heard> run; for (int k = 0; k < 400; ++k) { run.push_back(Footfall(Region::Crownreach, 0, 900.f, false, Stuff::Stone)); }
			std::set<int> takes; float loudest = 0.f, softest = 1.f;
			for (size_t k = 0; k < run.size(); ++k)
			{
				CHECK(run[k].sound >= 0); takes.insert(run[k].sound); loudest = std::max(loudest, run[k].volume); softest = std::min(softest, run[k].volume);
				for (size_t j = 1; j <= 4 && j <= k; ++j) { CHECKM(run[k].sound != run[k - j].sound, "step %zu comes back after %zu", k, j); }
				CHECK(run[k].pitch > 0.94f && run[k].pitch < 1.06f);
			}
			CHECKM(takes.size() == 12 && loudest <= 0.74f && softest > 0.40f, "%zu takes between %.2f and %.2f", takes.size(), static_cast<double>(softest), static_cast<double>(loudest));
			// The floor decides: paving in the rain, a tiled roof, planks, earth, a puddle.
			const auto On = [](Region r, Stuff on, uint32_t tags, bool wet, float level) { std::string n = Sounds()[static_cast<size_t>(Footfall(r, tags, 500.f, wet, on, level).sound)].id; return n.substr(5, n.size() - 7); };
			CHECK(On(Region::Crownreach, Stuff::Stone, 0, false, 1.f) == "wet"); CHECK(On(Region::Crownreach, Stuff::Stone, 0, false, 0.9f) == "tile");
			CHECK(On(Region::Crownreach, Stuff::Wood, 0, false, 1.f) == "wood"); CHECK(On(Region::CedarVale, Stuff::Soft, 0, false, 1.f) == "leaf"); CHECK(On(Region::Crownreach, Stuff::Soft, 0, false, 1.f) == "grass");
			CHECK(On(Region::Crownreach, Stuff::Stone, 0, true, 1.f) == "water"); CHECK(On(Region::Crownreach, Stuff::Stone, ST_Wire, false, 1.f) == "wire");
		}
		// A combo never plays the same swing twice in a row, and every take has its turn. What has one take is left alone.
		{
			const auto Takes = [](const char* id, size_t count)
			{
				const Heard plain{FindSound(id), 0.8f, 1.1f, true};
				CHECKM(plain.sound >= 0, "%s is missing", id);
				std::set<int> all; std::vector<int> run;
				for (int k = 0; k < 300; ++k)
				{
					const Heard h = Vary(plain);
					all.insert(h.sound); run.push_back(h.sound);
					CHECK(h.flat && h.pitch > 1.1f * 0.965f && h.pitch < 1.1f * 1.035f && h.volume > 0.8f * 0.9f && h.volume < 0.8f * 1.05f);
				}
				CHECKM(all.size() == count, "%s has %zu takes", id, all.size());
				for (size_t k = 1; k < run.size(); ++k) { for (size_t j = 1; j <= std::min<size_t>(count / 2, 4) && j <= k; ++j) { CHECKM(run[k] != run[k - j], "%s comes back after %zu", id, j); } }
			};
			Takes("swing_light", 8); Takes("swing_heavy", 8); Takes("swing_huge", 6); Takes("parry", 6); Takes("block", 5); Takes("hurt", 5); Takes("dodge_roll", 4); Takes("hit_steel", 3); Takes("glint", 2); Takes("gasp", 3);
			const Heard one{FindSound("phase"), 0.7f, 0.9f, true}, same = Vary(one);
			CHECK(same.sound == one.sound && same.volume == one.volume && same.pitch == one.pitch); CHECK(Vary(Heard()).sound < 0);
			// What the great blows, the kills out of the dark, the arrows, the arts and the camps ask for.
			for (const char* id : {"great_sword_in", "great_gun_in", "great_thud", "guard_break_great", "glint_cross", "last_fall", "saddle_up", "skill_run", "call_lightning", "body_wall", "ice_shatter", "mix_overload", "awake_breath", "cask_blast", "art_sun", "gasp_ear", "slay_giant", "camp_horn", "bow_full", "arrow_whistle", "oar", "observe_place", "cross_fall"}) { CHECKM(FindSound(id) >= 0, "%s is missing", id); }
		}
		// The three eastern lands of the second shore have air, music and ground that no other land uses, and a new tune is not an old one at another speed.
		std::set<int> used;
		for (const Region r : {Region::OrchardOfNames, Region::MirrorCoast, Region::StillwaterReach})
		{
			const Score walk = ScoreFor(r, false, false, false, 0.f), fight = ScoreFor(r, false, false, true, 0.f), guardian = ScoreFor(r, false, true, true, 0.f);
			for (const int id : {walk.ambience, walk.music, fight.music, guardian.music}) { CHECKM(id >= 0 && used.insert(id).second, "%s borrows its music", GetRegion(r).name); }
			for (int o = 0; o < 6; ++o) { const Score other = ScoreFor(static_cast<Region>(o), false, false, false, 0.f); CHECKM(other.ambience != walk.ambience && other.music != walk.music, "%s sounds like another land", GetRegion(r).name); }
			std::set<int> feet; for (int k = 0; k < 200; ++k) { feet.insert(Footfall(r, 0, 400.f, false).sound); }
			CHECKM(feet.size() == 12, "%s has %zu steps", GetRegion(r).name, feet.size());
			for (const int id : feet) { CHECKM(used.insert(id).second, "%s borrows its ground", GetRegion(r).name); }
			// Loud and quiet parts stay within a few steps of each other, so nothing jumps out of a loop.
			const std::vector<float> tune = RenderSound(walk.music, rate); const size_t two = static_cast<size_t>(rate) * 2; float least = 1.f, most = 0.f;
			for (size_t a = 0; a + two <= tune.size(); a += two) { const float v = Rms(std::vector<float>(tune.begin() + static_cast<std::ptrdiff_t>(a), tune.begin() + static_cast<std::ptrdiff_t>(a + two))); least = std::min(least, v); most = std::max(most, v); }
			CHECKM(least > 0.03f && most < 0.36f && most < least * 6.f, "%s walks between %.3f and %.3f", GetRegion(r).name, static_cast<double>(least), static_cast<double>(most));
		}
	}
	return Done("sound");
}
