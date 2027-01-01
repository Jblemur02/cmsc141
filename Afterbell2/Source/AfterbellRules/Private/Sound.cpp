// What is heard, when and how loud. Bells, blades, wind and drums from sines and noise stand in for every recording that Tools/Sound has not made.
#include "ab/Sound.h"
#include "ab/ArmSheet.h"
#include "ab/Game.h"
#include "ab/Marks.h"
#include <cstdio>
#include <cstring>
#include <map>

namespace ab
{
namespace
{
/** A buffer that wraps when it holds a loop, so tails fold back to the start and the seam is silent. */
struct Mix1
{
	std::vector<float> s;
	int rate = 44100;
	bool wrap = false;
	Rng rng{1};
	std::string* sheet = nullptr;       // when set, nothing sounds: every note is written down instead
	Mix1(float seconds, int r, bool loop, uint32_t seed) : s(static_cast<size_t>(seconds * static_cast<float>(r))), rate(r), wrap(loop), rng(seed) {}
	size_t At(float t) const { return static_cast<size_t>(std::max(0.f, t) * static_cast<float>(rate)); }
	void Put(size_t i, float v) { if (wrap) { s[i % s.size()] += v; } else if (i < s.size()) { s[i] += v; } }
	float Seconds() const { return static_cast<float>(s.size()) / static_cast<float>(rate); }
};
struct Partial { float ratio, amp, decay; };
/** Writes one note down: what plays it, when, for how long, from which pitch to which, how loud, and two words about the tone. */
bool Written(const Mix1& m, char who, float t0, float len, float f0, float f1, float amp, float a = 0.f, float b = 0.f)
{
	if (!m.sheet) { return false; }
	char line[160]; std::snprintf(line, sizeof line, "%c %.4f %.4f %.3f %.3f %.4f %.4f %.4f\n", who, static_cast<double>(t0), static_cast<double>(len), static_cast<double>(f0), static_cast<double>(f1), static_cast<double>(amp), static_cast<double>(a), static_cast<double>(b));
	*m.sheet += line; return true;
}
char Matter(const std::vector<Partial>& ps);
/** Attack and release edges that never click. */
float Edge(float t, float len, float in, float out) { return std::min(1.f, std::min(t / std::max(in, 0.0005f), (len - t) / std::max(out, 0.0005f))); }

void Tone(Mix1& m, float t0, float len, float f0, float f1, float amp, float decay, float in = 0.002f, float vibrato = 0.f, float rateV = 5.f)
{
	if (Written(m, 'T', t0, len, f0, f1, amp, decay, in)) { return; }
	const size_t n = m.At(len), o = m.At(t0);
	float ph = m.rng.F() * 6.28f;
	const float dt = 1.f / static_cast<float>(m.rate);
	for (size_t i = 0; i < n; ++i)
	{
		const float t = static_cast<float>(i) * dt, k = t / len;
		const float f = f0 * std::pow(f1 / f0, k) * (1.f + vibrato * std::sin(2.f * kPi * rateV * t));
		ph += 2.f * kPi * f * dt; if (ph > 6.2831853f) { ph -= 6.2831853f; }
		m.Put(o + i, std::sin(ph) * amp * (decay > 0.f ? std::exp(-t / decay) : 1.f) * Edge(t, len, in, 0.01f));
	}
}
void Modes(Mix1& m, float t0, float f, const std::vector<Partial>& ps, float amp, float stretch = 1.f)
{
	if (Written(m, Matter(ps), t0, ps[0].decay * stretch, f, f, amp)) { return; }
	for (const Partial& p : ps)
	{
		const float d = p.decay * stretch;
		if (f * p.ratio > static_cast<float>(m.rate) * 0.45f) { continue; }
		Tone(m, t0, std::min(d * 6.f, 14.f), f * p.ratio, f * p.ratio, amp * p.amp, d, 0.0012f);
	}
}
/** Noise through a sweeping band. `shape` 0 decays, 1 swells and falls, 2 holds. */
void Hiss(Mix1& m, float t0, float len, float f0, float f1, float q, float amp, int shape, float decay = 0.1f)
{
	if (Written(m, 'H', t0, len, f0, f1, amp, static_cast<float>(shape), decay)) { return; }
	const size_t n = m.At(len), o = m.At(t0);
	float s1 = 0.f, s2 = 0.f;
	const float dt = 1.f / static_cast<float>(m.rate);
	for (size_t i = 0; i < n; ++i)
	{
		const float t = static_cast<float>(i) * dt, k = t / len, f = std::min(f0 * std::pow(f1 / f0, k), static_cast<float>(m.rate) * 0.42f);
		// Trapezoidal filter: stable at every frequency and width.
		const float g = std::tan(kPi * f * dt), a1 = 1.f / (1.f + g * (g + 1.f / q)), x = m.rng.F() * 2.f - 1.f - s2;
		const float band = a1 * (s1 + g * x), low = s2 + g * band;
		s1 = 2.f * band - s1; s2 = 2.f * low - s2;
		const float e = shape == 0 ? std::exp(-t / decay) : (shape == 1 ? std::pow(std::sin(kPi * std::pow(k, 0.7f)), 2.f) : 1.f);
		m.Put(o + i, band * amp * e * Edge(t, len, 0.0015f, 0.008f));
	}
}
void Drum(Mix1& m, float t0, float f, float amp, float decay = 0.22f) { if (Written(m, 'D', t0, decay, f, f, amp)) { return; } Tone(m, t0, decay * 5.f, f * 1.9f, f * 0.92f, amp * 0.35f, decay * 0.4f); Tone(m, t0, decay * 5.f, f, f * 0.9f, amp, decay); Hiss(m, t0, 0.05f, 900.f, 300.f, 0.8f, amp * 0.5f, 0, 0.012f); }
/** Plucked string. */
void Pluck(Mix1& m, float t0, float f, float amp, float ring = 1.6f, float bright = 0.55f)
{
	if (Written(m, 'P', t0, ring, f, f, amp, bright)) { return; }
	const float len = std::min(ring * 2.4f, 6.f);
	const size_t n = m.At(len), o = m.At(t0);
	const float period = static_cast<float>(m.rate) / f - 0.5f;
	const size_t whole = static_cast<size_t>(period); const float frac = period - static_cast<float>(whole);
	std::vector<float> d(whole + 2);
	float lp = 0.f, lean = 0.f; for (float& v : d) { lp += bright * ((m.rng.F() * 2.f - 1.f) - lp); v = lp; lean += v; }
	for (float& v : d) { v -= lean / static_cast<float>(d.size()); }   // a string that starts off centre pushes the whole mix aside for seconds
	const float loss = std::pow(0.001f, 1.f / (f * ring * 1.6f));
	size_t w = 0; float prev = 0.f;
	for (size_t i = 0; i < n; ++i)
	{
		const size_t r0 = (w + 1) % d.size(), r1 = (w + 2) % d.size();
		const float x = d[r1] + (d[r0] - d[r1]) * frac, y = (x + prev) * 0.5f * loss; prev = x;
		d[w] = y; w = (w + 1) % d.size();
		m.Put(o + i, y * amp * Edge(static_cast<float>(i) / static_cast<float>(m.rate), len, 0.001f, 0.2f));
	}
}
/** End-blown flute: breath first, then the note. */
void Flute(Mix1& m, float t0, float len, float f, float amp, float bend = 0.97f)
{
	if (Written(m, 'F', t0, len, f, f, amp, bend)) { return; }
	Tone(m, t0, 0.16f, f * bend, f, amp * 0.6f, 0.f, 0.05f);
	Tone(m, t0 + 0.13f, len, f, f, amp, 0.f, 0.05f, 0.006f, 4.8f); Tone(m, t0 + 0.13f, len, f * 2.f, f * 2.f, amp * 0.22f, 0.f, 0.08f, 0.006f, 4.8f); Tone(m, t0 + 0.13f, len, f * 3.f, f * 3.f, amp * 0.07f, 0.f, 0.1f, 0.006f, 4.8f);
	Hiss(m, t0, len, f * 2.f, f * 2.2f, 5.f, amp * 0.16f, 1);
}
/** Wordless voices: a few detuned saws through two vowel bands. */
void Voices(Mix1& m, float t0, float len, float f, float amp, float v1 = 620.f, float v2 = 1080.f)
{
	if (Written(m, 'V', t0, len, f, f, amp, v1, v2)) { return; }
	const size_t n = m.At(len), o = m.At(t0);
	const float dt = 1.f / static_cast<float>(m.rate); float ph[3] = {0.1f, 0.4f, 0.7f}, l1 = 0.f, b1 = 0.f, l2 = 0.f, b2 = 0.f;
	const float c1 = 2.f * std::sin(kPi * v1 * dt), c2 = 2.f * std::sin(kPi * v2 * dt);
	for (size_t i = 0; i < n; ++i)
	{
		const float t = static_cast<float>(i) * dt; float x = 0.f;
		for (int k = 0; k < 3; ++k) { ph[k] += f * (1.f + 0.004f * static_cast<float>(k - 1) + 0.004f * std::sin(t * (4.1f + static_cast<float>(k)))) * dt; ph[k] -= std::floor(ph[k]); x += ph[k] * 2.f - 1.f; }
		l1 += c1 * b1; b1 += c1 * (x - l1 - b1 / 6.f); l2 += c2 * b2; b2 += c2 * (x - l2 - b2 / 8.f);
		m.Put(o + i, (b1 + b2 * 0.6f) * amp * 0.12f * Edge(t, len, std::min(0.5f, len * 0.35f), std::min(0.7f, len * 0.4f)));
	}
}
/** The throat of an animal: a buzz that glides through `f`, through two bands, with `rough` breaking it up and `trill` fluttering it. */
void Cry(Mix1& m, float t0, float len, const std::vector<float>& f, float amp, float v1, float v2, float rough, float trill = 0.f, float depth = 0.f)
{
	const size_t n = m.At(len), o = m.At(t0);
	const float dt = 1.f / static_cast<float>(m.rate), c1 = 2.f * std::sin(kPi * v1 * dt), c2 = 2.f * std::sin(kPi * v2 * dt);
	float ph = 0.f, sub = 0.f, shake = 0.f, l1 = 0.f, b1 = 0.f, l2 = 0.f, b2 = 0.f;
	for (size_t i = 0; i < n; ++i)
	{
		const float t = static_cast<float>(i) * dt, k = t / len * static_cast<float>(f.size() - 1);
		const size_t a = std::min(static_cast<size_t>(k), f.size() - 2);
		const float hz = Lerp(f[a], f[a + 1], Smooth(0.f, 1.f, k - static_cast<float>(a)));
		shake += (m.rng.F() * 2.f - 1.f - shake) * 0.012f;
		ph += hz * (1.f + rough * 2.2f * shake) * dt; ph -= std::floor(ph); sub += hz * 0.5f * dt; sub -= std::floor(sub);
		const float x = (ph * 2.f - 1.f) * (1.f - rough * 0.55f * (sub < 0.5f ? 1.f : 0.f)) + (m.rng.F() * 2.f - 1.f) * (0.08f + 0.30f * rough);
		l1 += c1 * b1; b1 += c1 * (x - l1 - b1 / 5.f); l2 += c2 * b2; b2 += c2 * (x - l2 - b2 / 7.f);
		m.Put(o + i, (b1 + b2 * 0.7f) * amp * 0.2f * (1.f - depth * (0.5f + 0.5f * std::sin(2.f * kPi * trill * t))) * Edge(t, len, len * 0.10f, len * 0.35f));
	}
}
void Room(Mix1& m, float wet, float seconds)
{
	if (Written(m, 'R', 0.f, seconds, 1.f, 1.f, wet)) { return; }
	const float scale = static_cast<float>(m.rate) / 44100.f;
	const int comb[4] = {1557, 1617, 1491, 1422}, pass[2] = {225, 556};
	std::vector<std::vector<float>> c(4), a(2); size_t ci[4] = {}, ai[2] = {}; float damp[4] = {};
	for (int k = 0; k < 4; ++k) { c[static_cast<size_t>(k)].assign(static_cast<size_t>(static_cast<float>(comb[k]) * scale) + 1, 0.f); }
	for (int k = 0; k < 2; ++k) { a[static_cast<size_t>(k)].assign(static_cast<size_t>(static_cast<float>(pass[k]) * scale) + 1, 0.f); }
	std::vector<float> out(m.s.size());
	// A loop runs twice, so its own tail is already in the room when it starts.
	for (int lap = m.wrap ? 0 : 1; lap < 2; ++lap)
	{
		for (size_t i = 0; i < m.s.size(); ++i)
		{
			float y = 0.f;
			for (size_t k = 0; k < 4; ++k) { float& z = c[k][ci[k]]; const float r = z, g = std::pow(0.001f, static_cast<float>(c[k].size()) / (static_cast<float>(m.rate) * seconds)); damp[k] += 0.62f * (r - damp[k]); z = m.s[i] + damp[k] * g; ci[k] = (ci[k] + 1) % c[k].size(); y += r; }
			for (size_t k = 0; k < 2; ++k) { float& z = a[k][ai[k]]; const float r = z; z = y + r * 0.5f; y = r - y * 0.5f; ai[k] = (ai[k] + 1) % a[k].size(); }
			out[i] = y;
		}
	}
	for (size_t i = 0; i < m.s.size(); ++i) { m.s[i] += out[i] * wet * 0.25f; }
}
std::vector<float> Finish(Mix1& m, float peak)
{
	float mean = 0.f; for (const float v : m.s) { mean += v; } mean /= static_cast<float>(std::max<size_t>(m.s.size(), 1));
	float hi = 1e-6f; for (float& v : m.s) { v -= mean; hi = std::max(hi, std::fabs(v)); }
	const float g = 1.35f / hi, top = std::tanh(1.35f);
	for (float& v : m.s) { v = std::tanh(v * g) / top * peak; }
	if (!m.wrap) { const size_t n = std::min(m.s.size() / 4, m.At(0.03f)); for (size_t i = 0; i < n; ++i) { m.s[m.s.size() - 1 - i] *= static_cast<float>(i) / static_cast<float>(n); } }
	return std::move(m.s);
}

const std::vector<Partial> kBell = {{0.5f, 0.55f, 5.2f}, {1.f, 0.8f, 3.6f}, {1.005f, 0.4f, 3.3f}, {1.19f, 0.6f, 2.6f}, {1.5f, 0.35f, 2.f}, {2.f, 0.7f, 1.7f}, {2.51f, 0.3f, 1.f}, {2.67f, 0.25f, 0.9f}, {3.01f, 0.3f, 0.8f}, {4.17f, 0.2f, 0.5f}, {5.43f, 0.13f, 0.3f}, {6.8f, 0.09f, 0.2f}};
const std::vector<Partial> kBlade = {{1.f, 0.7f, 0.16f}, {1.63f, 0.6f, 0.22f}, {2.41f, 0.6f, 0.14f}, {3.27f, 0.45f, 0.10f}, {4.63f, 0.3f, 0.07f}, {5.9f, 0.2f, 0.05f}};

struct Family { const char* id; float f; float ring; float thud; float hiss; float bright; const std::vector<Partial>* modes; };
const std::vector<Partial> kBronze = {{1.f, 0.9f, 0.5f}, {1.19f, 0.6f, 0.42f}, {1.5f, 0.4f, 0.3f}, {2.f, 0.6f, 0.26f}, {2.74f, 0.35f, 0.16f}, {4.1f, 0.2f, 0.08f}};
const std::vector<Partial> kWood = {{1.f, 1.f, 0.045f}, {2.57f, 0.45f, 0.028f}, {4.6f, 0.25f, 0.016f}};
const std::vector<Partial> kStone = {{1.f, 1.f, 0.035f}, {1.71f, 0.7f, 0.03f}, {2.9f, 0.4f, 0.02f}, {5.2f, 0.25f, 0.012f}};
const std::vector<Partial> kChina = {{1.f, 0.8f, 0.10f}, {2.31f, 0.7f, 0.12f}, {3.9f, 0.5f, 0.09f}, {6.1f, 0.35f, 0.06f}, {8.3f, 0.2f, 0.04f}};
const std::vector<Partial> kGlass = {{1.f, 0.6f, 0.22f}, {2.76f, 0.7f, 0.26f}, {5.4f, 0.45f, 0.18f}, {8.9f, 0.25f, 0.1f}};
const std::vector<Partial> kString = {{1.f, 1.f, 0.12f}, {2.f, 0.5f, 0.09f}, {3.f, 0.3f, 0.06f}};
// Green wood that gives, warm wax, a branch of coral, a sheaf of paper, a purse.
const std::vector<Partial> kSap = {{1.f, 1.f, 0.09f}, {1.42f, 0.6f, 0.07f}, {2.2f, 0.35f, 0.03f}, {3.7f, 0.15f, 0.015f}};
const std::vector<Partial> kWax = {{1.f, 1.f, 0.05f}, {1.31f, 0.8f, 0.04f}, {1.9f, 0.25f, 0.02f}};
const std::vector<Partial> kCoral = {{1.f, 0.7f, 0.03f}, {1.83f, 0.8f, 0.045f}, {3.3f, 0.6f, 0.03f}, {5.6f, 0.4f, 0.02f}, {7.1f, 0.3f, 0.015f}};
const std::vector<Partial> kPaper = {{1.f, 0.5f, 0.02f}, {2.2f, 0.4f, 0.015f}, {4.7f, 0.3f, 0.012f}};
const std::vector<Partial> kCoin = {{1.f, 0.5f, 0.30f}, {1.47f, 0.7f, 0.34f}, {2.09f, 0.6f, 0.26f}, {2.56f, 0.4f, 0.22f}, {3.6f, 0.3f, 0.14f}};
char Matter(const std::vector<Partial>& ps) { return &ps == &kBell ? 'B' : &ps == &kBronze ? 'Z' : &ps == &kWood ? 'W' : &ps == &kStone ? 'S' : &ps == &kGlass ? 'G' : &ps == &kBlade ? 'L' : 'M'; }
const std::vector<Family>& Families()
{
	static const std::vector<Family> f = {
		{"steel", 1320.f, 1.f, 0.55f, 3600.f, 0.55f, &kBlade}, {"bronze", 415.f, 1.3f, 0.8f, 1500.f, 0.3f, &kBronze}, {"wire", 2350.f, 0.7f, 0.25f, 6200.f, 0.7f, &kBlade},
		{"wood", 290.f, 1.f, 0.7f, 1200.f, 0.45f, &kWood}, {"wind", 620.f, 0.5f, 0.2f, 2400.f, 1.5f, &kString}, {"porcelain", 1650.f, 1.f, 0.4f, 4800.f, 0.5f, &kChina},
		{"iron", 235.f, 0.8f, 1.1f, 900.f, 0.4f, &kBronze}, {"stone", 175.f, 1.f, 1.3f, 700.f, 0.8f, &kStone}, {"glass", 2100.f, 1.f, 0.2f, 7400.f, 0.4f, &kGlass},
		{"ice", 980.f, 0.8f, 0.8f, 5200.f, 0.7f, &kGlass}, {"string", 340.f, 1.f, 0.5f, 2600.f, 0.35f, &kString}, {"water", 132.f, 1.6f, 1.f, 1000.f, 1.8f, &kString},
		{"sap", 208.f, 1.1f, 0.6f, 1700.f, 1.0f, &kSap}, {"wax", 118.f, 1.2f, 1.4f, 480.f, 0.5f, &kWax}, {"coral", 760.f, 1.1f, 0.9f, 3100.f, 1.2f, &kCoral},
		{"paper", 540.f, 0.4f, 0.15f, 5600.f, 1.9f, &kPaper}, {"coin", 2780.f, 1.2f, 0.5f, 6600.f, 0.3f, &kCoin}};
	return f;
}
const char* const kCues[] = {"none", "elbow", "taps", "lowbell", "crouch", "inhale", "arms", "draw", "chant", "dive", "scrape", "flash", "fan", "stomp"};
const char* const kLands[] = {"crownreach", "cedar", "harbor", "ash", "white", "court",
	"delta", "ochre", "basalt", "orchard", "mirror", "stillwater"};
constexpr int kScored = static_cast<int>(sizeof(kLands) / sizeof(kLands[0]));

/** Impact on a body or armour: transient, the weapon's own ring, then weight. */
void Impact(Mix1& m, const Family& f, bool finisher)
{
	const float low = finisher ? 0.80f : 1.f;
	Hiss(m, 0.f, 0.05f, f.hiss * 1.6f, f.hiss * 0.7f, 0.9f, 1.1f, 0, 0.007f);
	Hiss(m, 0.f, 0.28f, f.hiss, f.hiss * 0.35f, 1.1f, f.bright, 0, finisher ? 0.07f : 0.035f);
	Modes(m, 0.f, f.f * low, *f.modes, 0.55f, f.ring * (finisher ? 2.4f : 1.f));
	Tone(m, 0.f, 0.4f, 150.f * low, 48.f, f.thud * (finisher ? 1.5f : 0.9f), finisher ? 0.13f : 0.06f);
	if (finisher) { Modes(m, 0.045f, f.f * 0.5f, *f.modes, 0.5f, f.ring * 3.f); Tone(m, 0.03f, 0.8f, 68.f, 34.f, 1.1f, 0.22f); Room(m, 0.5f, 1.1f); }
}

struct Land { float root; float bpm; int scale[5]; uint32_t seed; };
const Land kLand[] = {
	{146.83f, 66.f, {0, 2, 5, 7, 9}, 11}, {130.81f, 56.f, {0, 3, 5, 7, 10}, 23}, {110.f, 60.f, {0, 1, 5, 7, 8}, 37},
	{98.f, 72.f, {0, 2, 3, 7, 8}, 41}, {164.81f, 52.f, {0, 2, 3, 7, 9}, 53}, {123.47f, 58.f, {0, 1, 5, 6, 10}, 67},
	{174.61f, 63.f, {0, 2, 4, 7, 9}, 79}, {103.83f, 76.f, {0, 1, 4, 7, 8}, 83}, {92.5f, 50.f, {0, 3, 5, 6, 10}, 97},
	{155.56f, 84.f, {0, 2, 4, 7, 11}, 101}, {138.59f, 60.f, {0, 2, 4, 6, 9}, 103}, {87.31f, 48.f, {0, 2, 3, 7, 10}, 107}};
float Note(const Land& l, int degree) { const int o = degree >= 0 ? degree / 5 : -((4 - degree) / 5), d = degree - o * 5; return l.root * std::pow(2.f, static_cast<float>(l.scale[d]) / 12.f + static_cast<float>(o)); }

/** Sixteen bars. Quiet walking music: drone, koto phrases that repeat with small changes, a flute that answers. */
void Wander(Mix1& m, const Land& l)
{
	const float beat = m.Seconds() / 64.f;
	for (int bar = 0; bar < 16; bar += 2) { const float t = static_cast<float>(bar) * 4.f * beat; Tone(m, t, beat * 9.f, l.root * 0.5f, l.root * 0.5f, 0.22f, 0.f, beat * 2.f, 0.002f, 0.4f); Tone(m, t, beat * 9.f, l.root * (bar % 8 == 6 ? 0.6674f : 0.7492f), l.root * (bar % 8 == 6 ? 0.6674f : 0.7492f), 0.13f, 0.f, beat * 2.5f, 0.003f, 0.3f); Voices(m, t, beat * 8.4f, l.root, 0.16f); }
	int phrase[2][8] = {}; int at = 5;
	for (auto& p : phrase) { for (int& n : p) { at = std::clamp(at + static_cast<int>(m.rng.Next() % 5u) - 2, 2, 11); n = m.rng.F() < 0.30f ? -99 : at; } }
	for (int bar = 0; bar < 16; ++bar)
	{
		const int* p = phrase[(bar / 2) % 4 == 3 ? 1 : bar % 2];
		if (bar % 8 == 7) { continue; }
		for (int e = 0; e < 8; ++e) { if (p[e] == -99) { continue; } int n = p[e]; if (bar >= 8 && e > 5) { n += static_cast<int>(m.rng.Next() % 3u) - 1; } const float t = (static_cast<float>(bar) * 4.f + static_cast<float>(e) * 0.5f) * beat + m.rng.R(0.f, 0.018f); Pluck(m, t, Note(l, n), 0.55f * (e % 4 == 0 ? 1.f : 0.7f), 2.f); if (e == 0) { Pluck(m, t + 0.02f, Note(l, n - 5), 0.35f, 2.6f, 0.35f); } }
	}
	int song = 7;
	for (const int bar : {3, 6, 7, 11, 14, 15}) { float t = static_cast<float>(bar) * 4.f * beat; for (int k = 0; k < 2; ++k) { song = std::clamp(song + static_cast<int>(m.rng.Next() % 5u) - 2, 4, 11); const float len = beat * (k ? 2.6f : 1.2f); Flute(m, t, len, Note(l, song), 0.20f); t += len + beat * 0.1f; } }
	for (int bar = 0; bar < 16; bar += 4) { Drum(m, static_cast<float>(bar) * 4.f * beat, 62.f, 0.32f, 0.3f); }
	Room(m, 0.75f, 2.6f);
}
/** Combat: drums in a 3-3-2 pattern under a low string figure. Boss fights add a bell and voices. */
void Fight(Mix1& m, const Land& l, bool boss)
{
	const int bars = 16; const float beat = m.Seconds() / static_cast<float>(bars * 4), s = beat * 0.25f;
	int riff[8]; for (int& r : riff) { r = static_cast<int>(m.rng.Next() % 4u); } riff[0] = 0; riff[6] = 3;
	for (int bar = 0; bar < bars; ++bar)
	{
		const float t = static_cast<float>(bar) * 4.f * beat; const bool full = bar % 8 >= 2, fill = bar % 4 == 3;
		for (const int q : {0, 6, 10}) { Drum(m, t + static_cast<float>(q) * s, 58.f, q ? 0.75f : 1.f, 0.2f); }
		if (full) { for (const int q : {3, 7, 11, 14}) { Drum(m, t + static_cast<float>(q) * s, 118.f, 0.34f, 0.09f); } for (int q = 0; q < 16; q += 2) { Hiss(m, t + static_cast<float>(q) * s, 0.06f, 5200.f, 4200.f, 2.f, q % 4 ? 0.14f : 0.22f, 0, 0.014f); } }
		if (fill) { for (int q = 12; q < 16; ++q) { Drum(m, t + static_cast<float>(q) * s, 92.f + 10.f * static_cast<float>(q - 12), 0.6f, 0.1f); } }
		const int lift = bar % 8 >= 6 ? 1 : (bar % 8 >= 4 ? 3 : 0);
		for (int q = 0; q < 8; ++q) { Pluck(m, t + static_cast<float>(q) * 2.f * s, Note(l, riff[q] + lift - 5), 0.62f, 0.5f, 0.4f); if (full && q % 2 == 0) { Pluck(m, t + static_cast<float>(q) * 2.f * s, Note(l, riff[q] + lift), 0.3f, 0.7f, 0.7f); } }
		if (boss && bar % 4 == 0) { Modes(m, t, l.root, kBell, 0.20f, 0.6f); }
		if (boss || bar >= 8) { if (bar % 2 == 0) { Voices(m, t, beat * 7.6f, Note(l, lift), boss ? 0.42f : 0.24f, 560.f, 940.f); Voices(m, t, beat * 7.6f, Note(l, lift + 3), boss ? 0.3f : 0.18f, 560.f, 940.f); } }
	}
	Room(m, 0.4f, 1.4f);
}
/** What the second shore adds to the walking music, each land with hands of its own. */
void Local(Mix1& m, const Land& l, int land)
{
	const float beat = m.Seconds() / 64.f;
	const auto At = [&](int bar, float b) { return (static_cast<float>(bar) * 4.f + b) * beat; };
	for (int bar = 0; bar < 16; ++bar)
	{
		switch (land)
		{
		case 6: // The Delta: two boatmen knock on their hulls, one a little late, and a second flute comes over the water after the first.
			if (bar % 4 != 3) { for (const float b : {0.f, 1.5f, 3.f}) { Modes(m, At(bar, b), 310.f, kWood, 0.16f, 1.6f); } Modes(m, At(bar, 2.08f), 392.f, kWood, 0.12f, 1.6f); }
			if (bar == 4 || bar == 8 || bar == 12) { Flute(m, At(bar, 0.4f), beat * 1.1f, Note(l, 12), 0.09f); Flute(m, At(bar, 1.7f), beat * 2.f, Note(l, 10), 0.09f); }
			break;
		case 7: // The Expanse: a hand drum that never quite stops, camel bells, and a reed that bends into its notes.
			for (const float b : {0.f, 1.5f, 2.5f}) { Drum(m, At(bar, b), b > 0.f ? 172.f : 96.f, b > 0.f ? 0.13f : 0.22f, b > 0.f ? 0.05f : 0.14f); }
			for (const float b : {0.75f, 3.25f, 3.5f}) { Hiss(m, At(bar, b), 0.05f, 4200.f, 3400.f, 3.f, 0.07f, 0, 0.012f); }
			if (bar % 2 == 0) { Modes(m, At(bar, 3.f), 1480.f, kBronze, 0.035f, 1.6f); Modes(m, At(bar, 3.33f), 1320.f, kBronze, 0.028f, 1.6f); }
			if (bar == 2 || bar == 10) { const int tune[5] = {8, 9, 8, 6, 5}; float t = At(bar, 0.f); for (int k = 0; k < 5; ++k) { const float len = beat * (k == 4 ? 3.f : 0.9f), f = Note(l, tune[k]); Tone(m, t, 0.14f, f * 0.94f, f, 0.10f, 0.f, 0.03f); Voices(m, t + 0.1f, len, f, 0.24f, 1150.f, 2300.f); t += len; } }
			break;
		default: // The March: hammers in the pit, five strokes and a rest, and men who hum so that the rope is pulled together.
			for (int k = 0; k < 5; ++k) { Modes(m, At(bar, 0.6f * static_cast<float>(k)), k == 0 ? 262.f : 330.f + 9.f * static_cast<float>(k), kStone, k == 0 ? 0.22f : 0.11f, 1.3f); }
			if (bar % 4 == 0) { Tone(m, At(bar, 0.f), beat * 6.f, 46.25f, 44.f, 0.16f, beat * 2.f, 0.2f); Modes(m, At(bar, 0.f), l.root * 2.f, kBronze, 0.07f, 3.f); }
			if (bar % 4 == 2) { for (const int n : {0, 3}) { Voices(m, At(bar, 0.f), beat * 6.5f, Note(l, n), 0.22f, 380.f, 760.f); } }
			break;
		}
	}
}
/** And to its fights. */
void LocalFight(Mix1& m, int land)
{
	const float s = m.Seconds() / 256.f;
	for (int bar = 0; bar < 16; ++bar)
	{
		const auto At = [&](int q) { return static_cast<float>(bar * 16 + q) * s; };
		switch (land)
		{
		case 6: for (const int q : {2, 5, 8, 13}) { Modes(m, At(q), q == 8 ? 620.f : 780.f, kWood, 0.30f, 1.3f); } if (bar % 4 == 3) { Hiss(m, At(8), 0.9f, 500.f, 1900.f, 1.1f, 0.22f, 1); } break;
		case 7: for (const int q : {0, 2, 3, 6, 8, 10, 11, 14}) { Drum(m, At(q), q % 8 == 0 ? 108.f : 196.f, q % 8 == 0 ? 0.34f : 0.20f, 0.05f); } if (bar % 2) { Hiss(m, At(12), 0.5f, 6200.f, 5200.f, 1.6f, 0.16f, 0, 0.16f); } break;
		default: for (const int q : {4, 12}) { Modes(m, At(q), 415.f, kBronze, 0.26f, 0.8f); Hiss(m, At(q), 0.03f, 5000.f, 3000.f, 0.9f, 0.3f, 0, 0.006f); } if (bar % 4 == 0) { Tone(m, At(0), 1.4f, 55.f, 30.f, 0.45f, 0.4f); } break;
		}
	}
}
void Weather(Mix1& m, int land)
{
	const float len = m.Seconds();
	// Gusts share the loop length so the wind breathes without a seam.
	const float centre[] = {380.f, 300.f, 260.f, 210.f, 520.f, 160.f, 320.f, 640.f, 180.f}, level[] = {0.5f, 0.35f, 0.4f, 0.45f, 0.9f, 0.45f, 0.26f, 0.8f, 0.55f};
	for (int layer = 0; layer < 3; ++layer)
	{
		float lo = 0.f, band = 0.f; const float dt = 1.f / static_cast<float>(m.rate), phase = m.rng.F() * 6.28f;
		for (int lap = 0; lap < 2; ++lap) { Rng same(static_cast<uint32_t>(land * 10 + layer + 1)); for (size_t i = 0; i < m.s.size(); ++i) { const float k = static_cast<float>(i) / static_cast<float>(m.s.size()), g = 0.55f + 0.45f * std::sin(2.f * kPi * k * static_cast<float>(layer + 1) + phase) * std::sin(2.f * kPi * k * 3.f + phase * 2.f); const float f = centre[land] * (1.f + 0.8f * static_cast<float>(layer)) * (0.75f + 0.6f * g), c = 2.f * std::sin(kPi * f * dt); lo += c * band; band += c * ((same.F() * 2.f - 1.f) - lo - band / 2.4f); if (lap) { m.s[i] += band * g * level[land] * (layer ? 0.32f : 0.6f); } } }
	}
	const auto T = [&] { return m.rng.F() * len; };
	switch (land)
	{
	case 0: for (int i = 0; i < 5; ++i) { Modes(m, T(), 1450.f + 180.f * static_cast<float>(i), kGlass, 0.035f, 3.f); } for (int i = 0; i < 3; ++i) { const float t = T(); Tone(m, t, 0.35f, 1250.f, 900.f, 0.05f, 0.2f, 0.03f); Tone(m, t + 0.42f, 0.3f, 1200.f, 860.f, 0.04f, 0.2f, 0.03f); } break;
	case 1: for (int i = 0; i < 16; ++i) { const float t = T(), f = m.rng.R(2300.f, 4200.f); for (int k = 0; k < 3 + i % 3; ++k) { Tone(m, t + 0.11f * static_cast<float>(k), 0.09f, f, f * m.rng.R(0.8f, 1.3f), 0.05f, 0.05f, 0.012f); } } for (int i = 0; i < 40; ++i) { Hiss(m, T(), 0.25f, 3800.f, 2400.f, 1.2f, 0.05f, 1); } break;
	case 2: for (int i = 0; i < 6; ++i) { const float t = len * static_cast<float>(i) / 6.f; Hiss(m, t, len / 4.f, 420.f, 900.f, 0.7f, 0.42f, 1); Hiss(m, t + 1.2f, 1.6f, 2400.f, 1500.f, 0.8f, 0.10f, 1); } for (int i = 0; i < 5; ++i) { const float t = T(); for (int k = 0; k < 3; ++k) { Tone(m, t + 0.34f * static_cast<float>(k), 0.3f, 1150.f, 760.f, 0.06f, 0.f, 0.05f, 0.02f, 22.f); } } for (int i = 0; i < 4; ++i) { Tone(m, T(), 0.9f, 170.f, 130.f, 0.10f, 0.f, 0.2f, 0.05f, 17.f); } break;
	case 3: for (int i = 0; i < 90; ++i) { Hiss(m, T(), 0.05f, m.rng.R(900.f, 3400.f), 700.f, 1.5f, m.rng.R(0.06f, 0.3f), 0, 0.01f); } for (int i = 0; i < 7; ++i) { Tone(m, T(), 1.4f, 62.f, 40.f, 0.30f, 0.5f, 0.1f); } break;
	case 4: for (int i = 0; i < 4; ++i) { Hiss(m, T(), 4.f, 700.f, 1500.f, 7.f, 0.35f, 1); } for (int i = 0; i < 3; ++i) { Tone(m, T(), 0.5f, 90.f, 60.f, 0.22f, 0.16f); } break;
	// Frogs in two choirs, water under planks, and one heron who objects.
	case 6: for (int i = 0; i < 26; ++i) { const float t = T(), f = m.rng.P(0.5f) ? 520.f : 690.f; for (int k = 0; k < 4; ++k) { Tone(m, t + 0.07f * static_cast<float>(k), 0.05f, f, f * 1.12f, 0.05f, 0.03f, 0.008f); } } for (int i = 0; i < 18; ++i) { const float f = m.rng.R(380.f, 900.f); Tone(m, T(), 0.09f, f, f * 1.7f, 0.08f, 0.03f); } for (int i = 0; i < 4; ++i) { Hiss(m, len * static_cast<float>(i) / 4.f, len / 3.f, 700.f, 1100.f, 0.8f, 0.12f, 1); } Voices(m, T(), 0.5f, 210.f, 0.16f, 900.f, 1700.f); break;
	// Sand that runs, canvas that slaps, and a bell on something with long legs.
	case 7: for (int i = 0; i < 7; ++i) { Hiss(m, T(), 2.6f, 5200.f, 6800.f, 2.4f, 0.16f, 1); } for (int i = 0; i < 12; ++i) { Hiss(m, T(), 0.14f, 900.f, 420.f, 1.1f, m.rng.R(0.12f, 0.3f), 0, 0.03f); } for (int i = 0; i < 5; ++i) { const float t = T(); for (int k = 0; k < 3; ++k) { Modes(m, t + 0.62f * static_cast<float>(k), 1210.f, kBronze, 0.04f, 1.2f); } } break;
	// Hammers far down, a stone that falls longer than it should, and rope under load.
	case 8: for (int i = 0; i < 9; ++i) { const float t = T(), f = m.rng.R(420.f, 640.f); for (int k = 0; k < 4; ++k) { Modes(m, t + 0.58f * static_cast<float>(k), f, kStone, 0.10f, 1.2f); } } for (int i = 0; i < 3; ++i) { float t = T(), gap = 0.5f; for (int k = 0; k < 7; ++k) { Modes(m, t, 300.f - 14.f * static_cast<float>(k), kStone, 0.16f - 0.018f * static_cast<float>(k), 1.f); t += gap; gap *= 0.8f; } } for (int i = 0; i < 5; ++i) { Hiss(m, T(), 0.7f, 260.f, 340.f, 12.f, 0.5f, 1); } for (int i = 0; i < 3; ++i) { Tone(m, T(), 2.4f, 48.f, 36.f, 0.2f, 0.9f, 0.3f); } break;
	default: for (int i = 0; i < 5; ++i) { Voices(m, len * static_cast<float>(i) / 5.f, len / 3.4f, i % 2 ? 87.31f : 92.5f, 0.26f, 420.f, 760.f); } for (int i = 0; i < 4; ++i) { Modes(m, T(), 196.f, kBell, 0.05f, 0.8f); } break;
	}
	Room(m, 0.35f, 1.8f);
}

/** Twenty bars of three. A cradle song under the fruit trees: low string, two light ones, and somebody who hums each name back. */
void Cradle(Mix1& m, const Land& l)
{
	const float beat = m.Seconds() / 60.f;
	const auto At = [&](int bar, float b) { return (static_cast<float>(bar) * 3.f + b) * beat; };
	const int ground[4] = {0, 3, 1, 4}, tune[2][5] = {{7, 8, 9, 8, 5}, {9, 8, 7, 5, 6}};
	const float at[5] = {0.f, 1.f, 1.5f, 2.f, 3.f}, held[5] = {0.9f, 0.4f, 0.4f, 0.8f, 2.4f};
	for (int bar = 0; bar < 20; ++bar)
	{
		const int low = ground[(bar / 2) % 4];
		Pluck(m, At(bar, 0.f), Note(l, low - 5), 0.5f, 2.6f, 0.35f); Pluck(m, At(bar, 1.f), Note(l, low + 2), 0.28f, 1.2f); Pluck(m, At(bar, 2.f), Note(l, low + 3), 0.24f, 1.2f);
		if (bar % 2 == 0) { Tone(m, At(bar, 0.f), beat * 7.f, Note(l, low - 5), Note(l, low - 5), 0.15f, 0.f, beat * 2.f, 0.002f, 0.4f); }
		// The tune is given on wood and string, and two bars later it comes back without words.
		if (bar % 5 == 0) { const int* n = tune[(bar / 5) % 2]; for (int k = 0; k < 5; ++k) { Pluck(m, At(bar, at[k]), Note(l, n[k]), 0.55f, 1.8f, 0.7f); Modes(m, At(bar, at[k]), Note(l, n[k] + 5), kWood, 0.10f, 2.2f); } }
		if (bar % 5 == 2) { const int* n = tune[(bar / 5) % 2]; for (int k = 0; k < 5; ++k) { Voices(m, At(bar, at[k]), beat * (held[k] + 0.5f), Note(l, n[k] - 5), 0.34f, 480.f, 900.f); } }
		if (bar == 9 || bar == 19) { Flute(m, At(bar, 0.f), beat * 2.2f, Note(l, 9), 0.14f); }
	}
	Room(m, 0.7f, 2.4f);
}
/** Sixteen bars that read the same from either end: every phrase in glass is answered by its own reflection. */
void Reflection(Mix1& m, const Land& l)
{
	const float beat = m.Seconds() / 64.f;
	int phrase[2][8] = {}; int at = 6;
	for (auto& p : phrase) { for (int& n : p) { at = std::clamp(at + static_cast<int>(m.rng.Next() % 5u) - 2, 3, 11); n = m.rng.F() < 0.36f ? -99 : at; } }
	for (int bar = 0; bar < 16; ++bar)
	{
		const int half = bar < 8 ? bar : 15 - bar; const bool back = bar >= 8;
		const float t = static_cast<float>(bar) * 4.f * beat;
		if (bar % 2 == 0) { const float f = Note(l, half < 4 ? -5 : -3); Tone(m, t, beat * 9.f, f, f, 0.18f, 0.f, beat * 3.f, 0.003f, 0.3f); Voices(m, t, beat * 8.f, Note(l, half < 4 ? 0 : 2), 0.11f, 610.f, 1430.f); }
		if (half % 4 == 3) { continue; }
		for (int e = 0; e < 8; ++e)
		{
			const int n = phrase[(half / 2) % 2][back ? 7 - e : e]; if (n == -99) { continue; }
			const float when = t + static_cast<float>(e) * 0.5f * beat;
			Modes(m, when, Note(l, n), kGlass, 0.11f, 1.6f); Pluck(m, when, Note(l, n), 0.30f, 2.4f, 0.8f);
			// The reflection lies under the note, a little late and a little dim.
			Pluck(m, when + beat * 0.75f, Note(l, 9 - n), 0.16f, 2.2f, 0.3f);
		}
	}
	for (const int bar : {3, 11}) { Flute(m, static_cast<float>(bar) * 4.f * beat, beat * 1.2f, Note(l, 9), 0.13f); Flute(m, (static_cast<float>(bar) * 4.f + 1.6f) * beat, beat * 2.f, Note(l, 7), 0.13f); }
	for (int i = 0; i < 4; ++i) { Hiss(m, m.Seconds() * static_cast<float>(i) / 4.f, m.Seconds() / 4.6f, 320.f, 1100.f, 0.8f, 0.10f, 1); }
	Room(m, 0.95f, 3.2f);
}
/** Sixteen slow bars on the lake. Tally strokes, four and then a rest where the fifth should be; an oar; one bell that nobody answers. */
void Tally(Mix1& m, const Land& l)
{
	const float beat = m.Seconds() / 64.f;
	const auto At = [&](int bar, float b) { return (static_cast<float>(bar) * 4.f + b) * beat; };
	for (int bar = 0; bar < 16; ++bar)
	{
		if (bar % 2 == 0) { Tone(m, At(bar, 0.f), beat * 9.f, l.root * 0.5f, l.root * 0.5f, 0.26f, 0.f, beat * 2.5f, 0.002f, 0.3f); Voices(m, At(bar, 0.f), beat * 8.4f, Note(l, bar % 8 == 6 ? 1 : 3), 0.22f, 380.f, 700.f); Voices(m, At(bar, 0.f), beat * 8.4f, Note(l, bar % 8 == 4 ? 7 : 5), 0.10f, 420.f, 820.f); }
		if (bar % 4 < 2) { const int n = 5 + (bar % 8) / 2; for (int k = 0; k < 4; ++k) { Pluck(m, At(bar, 0.8f * static_cast<float>(k)), Note(l, k == 3 ? n + 2 : n), 0.42f, 2.8f, 0.45f); } }
		if (bar % 8 == 2) { float t = At(bar, 1.f); for (const int n : {12, 11, 8, 10}) { const float len = beat * (n == 10 ? 2.8f : 0.9f); Flute(m, t, len, Note(l, n), 0.15f, 0.99f); t += len + beat * 0.1f; } }
		Hiss(m, At(bar, 0.f), beat * 1.9f, 240.f, 620.f, 1.1f, 0.12f, 1); if (bar % 2) { Modes(m, At(bar, 2.f), 190.f, kWood, 0.14f, 1.2f); }
	}
	Modes(m, At(0, 0.f), l.root * 2.f, kBell, 0.13f, 1.1f); Modes(m, At(8, 0.f), l.root * 2.f, kBell, 0.10f, 1.1f);
	Room(m, 0.85f, 3.f);
}
/** What each of the three brings to the drums. */
void EastFight(Mix1& m, const Land& l, int land, bool boss)
{
	const float s = m.Seconds() / 256.f;
	for (int bar = 0; bar < 16; ++bar)
	{
		const auto At = [&](float q) { return (static_cast<float>(bar) * 16.f + q) * s; };
		if (land == 9)
		{
			// Pruning poles against the beat, in threes, and a branch that gives way.
			for (int k = 0; k < 6; ++k) { Modes(m, At(16.f / 6.f * static_cast<float>(k)), k % 3 ? 540.f : 405.f, kWood, k % 3 ? 0.24f : 0.42f, 1.5f); }
			if (bar % 4 == 1) { for (int k = 0; k < 3; ++k) { Voices(m, At(4.f * static_cast<float>(k)), s * 3.6f, Note(l, 5 + k), 0.30f, 700.f, 1200.f); } }
			if (bar % 8 == 7) { for (int k = 0; k < 6; ++k) { Hiss(m, At(8.f + 0.7f * static_cast<float>(k)), 0.05f, 2100.f - 200.f * static_cast<float>(k), 700.f, 1.8f, 0.5f, 0, 0.012f); } }
		}
		else if (land == 10)
		{
			// Glass up one bar and down the next, and the sea drawing breath under it.
			for (int k = 0; k < 8; ++k) { const int up = bar % 2 ? 7 - k : k; Modes(m, At(2.f * static_cast<float>(k)), Note(l, 5 + up), kGlass, 0.15f, 0.7f); }
			if (bar % 2 == 0) { Hiss(m, At(0.f), s * 30.f, 260.f, 1500.f, 1.f, 0.24f, 1); }
			if (bar % 4 == 3) { Modes(m, At(12.f), 2350.f, kBlade, 0.12f, 1.2f); }
		}
		else
		{
			// Oars, four strokes and a rest, a low bell, and men who count.
			if (bar % 5 != 4) { Hiss(m, At(0.f), s * 7.f, 200.f, 760.f, 1.3f, 0.40f, 1); Modes(m, At(7.f), 150.f, kWood, 0.5f, 1.1f); }
			if (bar % 4 == 0) { Modes(m, At(0.f), l.root, kBell, 0.24f, 0.8f); }
			for (const float q : {0.f, 4.f, 8.f}) { Voices(m, At(q), s * 3.f, Note(l, bar % 4 == 2 ? 1 : 0), 0.34f, 360.f, 640.f); }
		}
	}
	Fight(m, l, boss);
}
/** Air for the same three. */
void EastWeather(Mix1& m, int land)
{
	const float len = m.Seconds();
	const auto T = [&] { return m.rng.F() * len; };
	for (int i = 0; i < 5; ++i) { const float f = land == 9 ? 420.f : land == 10 ? 560.f : 230.f; Hiss(m, len * static_cast<float>(i) / 5.f, len / 2.7f, f * m.rng.R(0.7f, 1.f), f * m.rng.R(1.1f, 1.8f), 0.9f, land == 10 ? 0.55f : 0.34f, 1); }
	if (land == 9)
	{
		// Leaves, bees at the fallen plums, a plum that falls, and a whisper that could be anybody's name.
		for (int i = 0; i < 46; ++i) { Hiss(m, T(), m.rng.R(0.2f, 0.5f), 3000.f, 4300.f, 1.3f, 0.07f, 1); }
		for (int i = 0; i < 6; ++i) { const float t = T(), f = m.rng.R(168.f, 214.f); Tone(m, t, 2.2f, f, f * 1.06f, 0.045f, 0.f, 0.6f, 0.03f, 23.f); Tone(m, t, 2.2f, f * 2.f, f * 2.12f, 0.02f, 0.f, 0.6f, 0.03f, 23.f); }
		for (int i = 0; i < 5; ++i) { const float t = T(); Tone(m, t, 0.12f, 140.f, 70.f, 0.20f, 0.03f); Hiss(m, t, 0.1f, 900.f, 500.f, 1.f, 0.12f, 0, 0.02f); }
		for (int i = 0; i < 4; ++i) { const float t = T(); Hiss(m, t, 0.24f, 1500.f, 2300.f, 5.f, 0.20f, 1); Hiss(m, t + 0.22f, 0.4f, 2500.f, 1100.f, 5.f, 0.16f, 1); }
		for (int i = 0; i < 8; ++i) { const float t = T(), f = m.rng.R(2600.f, 3300.f); for (int k = 0; k < 2 + i % 3; ++k) { Tone(m, t + 0.14f * static_cast<float>(k), 0.11f, f, f * 0.86f, 0.035f, 0.06f, 0.012f); } }
	}
	else if (land == 10)
	{
		// Surf that comes in on salt, gulls, and the mirrors ticking as they warm.
		for (int i = 0; i < 3; ++i) { const float t = len * static_cast<float>(i) / 3.f; Hiss(m, t, len / 3.6f, 260.f, 1300.f, 0.7f, 0.55f, 1); Hiss(m, t + 2.6f, 2.4f, 5200.f, 2600.f, 1.2f, 0.16f, 1); }
		for (int i = 0; i < 5; ++i) { const float t = T(), f = m.rng.R(1300.f, 1600.f); for (int k = 0; k < 2 + i % 3; ++k) { Tone(m, t + 0.40f * static_cast<float>(k), 0.34f, f, f * 0.62f, 0.05f, 0.f, 0.05f, 0.03f, 19.f); } }
		for (int i = 0; i < 9; ++i) { Modes(m, T(), m.rng.R(1900.f, 3100.f), kGlass, 0.028f, 1.8f); }
		for (int i = 0; i < 24; ++i) { Hiss(m, T(), 0.03f, 5200.f, 3600.f, 2.f, 0.09f, 0, 0.008f); }
	}
	else
	{
		// Small waves under hulls, wet paper, a rope that takes the strain, a loon, and a ferry bell a long way off.
		for (int i = 0; i < 22; ++i) { const float f = m.rng.R(300.f, 700.f); Tone(m, T(), 0.10f, f, f * 1.6f, 0.07f, 0.035f); }
		for (int i = 0; i < 12; ++i) { const float t = T(); for (int k = 0; k < 5; ++k) { Hiss(m, t + 0.045f * static_cast<float>(k), 0.05f, 2300.f, 3100.f, 1.6f, 0.10f, 0, 0.012f); } }
		for (int i = 0; i < 4; ++i) { Tone(m, T(), 1.1f, 128.f, 104.f, 0.09f, 0.f, 0.25f, 0.06f, 15.f); }
		for (int i = 0; i < 2; ++i) { const float t = len * (0.2f + 0.5f * static_cast<float>(i)); Tone(m, t, 0.9f, 620.f, 830.f, 0.07f, 0.f, 0.25f, 0.01f, 6.f); Tone(m, t + 0.9f, 1.5f, 830.f, 560.f, 0.07f, 0.f, 0.08f, 0.012f, 6.f); }
		Modes(m, len * 0.45f, 174.6f, kBell, 0.07f, 0.9f);
	}
	Room(m, 0.4f, 2.f);
}

constexpr int kTakes = 12;           // of every step
struct Item { SoundDef def; float seconds; float peak; void (*make)(Mix1&, int); int arg; };
#include "SoundReed.inc"
struct Takes { const char* id; int count; };
struct Wanted { const char* id; const char* like; float seconds; int takes; };
/**
 * Sounds that are heard often come in several takes, named _b, _c, _d after the first. Then the sounds that exist only as recordings:
 * until Tools/Sound has made them, each is the synthesized one it is like, cut to its own length. What the list above has already keeps its place.
 */
void MoreTakes(std::vector<Item>& v)
{
	static const Takes more[] = {
		{"swing_light", 8}, {"swing_heavy", 8}, {"swing_huge", 6}, {"parry", 6}, {"block", 5}, {"guard_break", 3}, {"riposte", 3}, {"takedown", 3}, {"hurt", 5}, {"kill", 4}, {"glint", 2}, {"swap", 4}, {"ground", 2},
		{"wave", 2}, {"volley", 2}, {"break", 3}, {"jump", 3}, {"land", 3}, {"land_hard", 2}, {"vault", 3}, {"grab", 3}, {"kick", 2}, {"slide", 2}, {"slip", 2}, {"dash", 3}, {"dodged", 3}, {"splash", 3}, {"grip_low", 2},
		{"mount", 2}, {"toss", 3}, {"roll_perfect", 2}, {"string_pull", 2}, {"string_loose", 4}, {"string_deep", 3}, {"latch", 2}, {"report", 3}, {"musket", 2}, {"stick", 4}, {"arrowfall", 2}, {"clack", 2}, {"bolt", 2},
		{"knock", 3}, {"thunder", 2}, {"arc", 3}, {"fire", 2}, {"kindle", 2}, {"frost", 2}, {"ice_crack", 3}, {"gale", 2}, {"react", 2}, {"wake", 2}, {"owed", 2}, {"roll", 3}, {"dodge_roll", 4}, {"hit_steel", 3},
		{"finish_steel", 3}, {"hit_bronze", 3}, {"finish_bronze", 3}, {"hit_wire", 3}, {"finish_wire", 3}, {"hit_wood", 3}, {"finish_wood", 3}, {"hit_wind", 3}, {"finish_wind", 3}, {"hit_porcelain", 3},
		{"finish_porcelain", 3}, {"hit_iron", 3}, {"finish_iron", 3}, {"hit_stone", 3}, {"finish_stone", 3}, {"hit_glass", 3}, {"finish_glass", 3}, {"hit_ice", 3}, {"finish_ice", 3}, {"hit_string", 3},
		{"finish_string", 3}, {"hit_water", 3}, {"finish_water", 3}, {"hit_sap", 3}, {"finish_sap", 3}, {"hit_wax", 3}, {"finish_wax", 3}, {"hit_coral", 3}, {"finish_coral", 3}, {"hit_paper", 3}, {"finish_paper", 3},
		{"hit_coin", 3}, {"finish_coin", 3}, {"hit_reed", 3}, {"finish_reed", 3}, {"hit_flint", 3}, {"finish_flint", 3}};
	static const Wanted deeds[] = {
		{"great_sword_in", "finish_steel", 0.90f, 1}, {"great_glaive_in", "finish_steel", 0.90f, 1}, {"great_knives_in", "finish_wire", 0.80f, 1}, {"great_spear_in", "finish_iron", 0.80f, 1},
		{"great_fans_in", "finish_paper", 0.80f, 1}, {"great_swords_in", "finish_steel", 0.90f, 1}, {"great_axe_in", "finish_iron", 0.90f, 1}, {"great_maul_in", "finish_stone", 0.90f, 1},
		{"great_rapier_in", "finish_steel", 0.80f, 1}, {"great_shield_in", "finish_iron", 0.80f, 1}, {"great_bow_in", "finish_string", 0.80f, 1}, {"great_staff_in", "finish_wood", 0.80f, 1},
		{"great_oar_in", "finish_wood", 0.90f, 1}, {"great_fists_in", "finish_wax", 0.70f, 1}, {"great_gun_in", "finish_iron", 0.90f, 1}, {"great_thud", "deepknock", 0.50f, 1}, {"great_through", "hit_sap", 0.50f, 2},
		{"great_out", "swing_heavy", 0.60f, 2}, {"great_step", "dodge_roll", 0.40f, 2}, {"guard_break_great", "guard_break", 1.30f, 1}, {"glint_cross", "glint", 0.35f, 2}, {"fall_back", "dodge_roll", 0.80f, 2},
		{"last_fall", "deepknock", 1.50f, 1}, {"saddle_up", "grab", 0.60f, 1}, {"saddle_sit", "mount", 0.60f, 1}, {"saddle_leap", "vault", 0.50f, 1}, {"saddle_off", "mount", 0.60f, 1}, {"skill_run", "skill", 1.70f, 1},
		{"skill_use", "mark", 0.16f, 1}, {"skill_whole", "mark", 0.60f, 1}, {"mark_foe", "ui_move", 0.12f, 1}, {"charge_earned", "ready", 0.20f, 1}, {"call_lightning", "ready", 0.28f, 1},
		{"call_fire", "kindle", 0.30f, 1}, {"call_frost", "ice_crack", 0.27f, 1}, {"call_wind", "gust", 0.28f, 1}, {"call_water", "splash", 0.30f, 1}, {"call_stone", "grind", 0.28f, 1}, {"call_wood", "thread", 0.28f, 1},
		{"call_light", "ready", 0.35f, 1}, {"call_art", "mark", 0.40f, 1}, {"call_lost", "deny", 0.40f, 1}, {"body_wall", "deepknock", 0.70f, 2}, {"body_ground", "dodge_roll", 0.66f, 2},
		{"freeze_solid", "freeze", 0.80f, 1}, {"ice_chip", "ice_crack", 0.36f, 3}, {"ice_shatter", "finish_glass", 1.03f, 2}, {"ice_thaw", "ice_gone", 0.70f, 1}, {"root_creak", "thicket", 0.50f, 2},
		{"burning_man", "kindle", 0.80f, 1}, {"weapon_drops", "clatter", 0.69f, 2}, {"ice_slip", "slip", 0.50f, 1}, {"mix_steam", "fades", 1.40f, 1}, {"mix_melt", "react", 0.90f, 1}, {"mix_overload", "thunder", 1.20f, 1},
		{"mix_blaze", "fire", 1.30f, 1}, {"mix_ice", "glasswall", 1.20f, 1}, {"mix_earth", "crumble", 0.90f, 1}, {"mix_other", "react", 0.90f, 1}, {"awake_breath", "surge", 2.20f, 1}, {"awake_wave", "gust", 0.70f, 2},
		{"soul_taken", "breath", 1.00f, 1}, {"edge_third", "arc", 0.47f, 1}, {"cask_blast", "thunder", 1.80f, 1}, {"stone_burst", "crumble", 1.29f, 1}, {"geyser", "flood", 1.50f, 1}, {"gale_burst", "gale", 1.10f, 1},
		{"shell_burst", "cloud", 0.70f, 1}, {"light_burst", "dawn", 0.90f, 1}, {"art_lantern", "kindle", 1.00f, 1}, {"art_tether", "bind", 0.80f, 1}, {"art_dusk", "swing_huge", 0.80f, 1},
		{"dusk_blade", "swing_light", 0.34f, 2}, {"art_shell", "cloud", 0.80f, 1}, {"art_salt", "heave", 0.98f, 1}, {"art_hush", "toll", 1.80f, 1}, {"art_grave", "fades", 1.50f, 1}, {"art_star", "storm", 1.30f, 1},
		{"star_falls", "thunder", 2.40f, 1}, {"art_chime", "bell", 1.20f, 1}, {"chime_bell", "bell", 1.00f, 1}, {"art_sun", "phase", 3.20f, 1}, {"sun_out", "boss_down", 3.00f, 1}, {"gasp", "doubt", 0.65f, 3},
		{"gasp_ear", "doubt", 0.70f, 2}, {"slay_throat", "takedown", 1.30f, 2}, {"slay_thrust", "takedown", 1.40f, 2}, {"slay_crush", "takedown", 1.50f, 1}, {"slay_shaft", "takedown", 1.50f, 1},
		{"slay_choke", "takedown", 1.70f, 1}, {"slay_drop", "takedown", 0.90f, 1}, {"slay_pull", "takedown", 1.20f, 1}, {"slay_drag", "takedown", 1.50f, 1}, {"slay_sleeper", "takedown", 1.00f, 1},
		{"slay_saddle", "takedown", 1.03f, 1}, {"slay_both", "takedown", 1.40f, 1}, {"slay_passing", "takedown", 0.63f, 1}, {"slay_cloth", "takedown", 1.00f, 1}, {"slay_giant", "takedown", 1.60f, 1},
		{"camp_drum", "toll", 1.20f, 1}, {"camp_fuse", "fire", 3.00f, 1}, {"camp_boom", "ground", 3.40f, 1}, {"camp_logs", "break", 2.40f, 1}, {"camp_beasts", "howl", 1.80f, 1}, {"camp_cage", "latch", 1.00f, 1},
		{"camp_horn", "horn", 3.60f, 1}, {"camp_art", "cue_stomp", 0.90f, 1}, {"bow_full", "clack", 0.09f, 1}, {"bow_tremble", "string_pull", 0.40f, 2}, {"breath_hold", "toss", 0.35f, 1},
		{"breath_gasp", "blow", 0.80f, 2}, {"bow_clean", "string_loose", 0.35f, 2}, {"arrow_head", "hit_sap", 0.30f, 2}, {"arrow_helmet", "clatter", 1.10f, 1}, {"arrow_arm", "hit_sap", 0.60f, 2},
		{"arrow_leg", "hit_sap", 0.50f, 2}, {"arrow_shield", "stick", 0.43f, 2}, {"arrow_weak", "hit_sap", 0.60f, 1}, {"arrow_stagger", "guard_break", 1.00f, 1}, {"arrow_close", "deepknock", 0.45f, 1},
		{"foe_draw", "string_pull", 1.00f, 2}, {"foe_loose", "string_loose", 0.50f, 2}, {"arrow_past", "swing_light", 0.33f, 4}, {"arrow_cut", "clatter", 0.41f, 2}, {"arrow_ground", "stick", 0.35f, 3},
		{"arrow_fire", "arc", 0.74f, 2}, {"arrow_rope", "whirl", 0.60f, 1}, {"arrow_whistle", "howl", 1.40f, 1}, {"arrow_blunt", "deepknock", 0.30f, 2}, {"arrow_choose", "gather", 0.20f, 1}, {"oar", "splash", 0.60f, 3},
		{"hull_bump", "land_hard", 0.80f, 2}, {"hull_step", "grab", 0.50f, 3}, {"observe_up", "toss", 0.30f, 1}, {"observe_place", "ui_move", 0.12f, 1}, {"observe_whole", "reveal", 1.00f, 1},
		{"cross_gate", "grind", 6.00f, 1}, {"cross_gate_open", "plate", 1.80f, 1}, {"cross_crack", "crumble", 1.45f, 1}, {"cross_fall", "crumble", 5.00f, 1}, {"cross_spar", "winch", 1.50f, 1},
		{"cross_spar_down", "bolt_seat", 1.10f, 1}, {"cross_horn", "horn", 2.20f, 1}, {"cross_over", "snort", 1.60f, 1}, {"cross_grate", "clatter", 0.60f, 1}, {"cross_grate_down", "plate", 1.30f, 1},
		{"cross_winch", "winch", 2.50f, 1}, {"cross_breath", "gust", 1.20f, 1}, {"cross_gale", "gale", 1.70f, 1}, {"cross_sling", "whirl", 1.60f, 1}, {"cross_stone", "crumble", 1.79f, 1},
		{"cross_stone_wide", "splash", 1.80f, 1}, {"cross_rope", "latch", 0.90f, 1}, {"cross_ship", "crumble", 3.00f, 1}, {"cross_ship_water", "splash", 5.00f, 1}, {"cross_caught", "land_hard", 0.72f, 1}};
	const auto Find = [&v](std::string_view id) { size_t i = 0; while (i < v.size() && v[i].def.id != id) { ++i; } return i; };
	const auto Copy = [&v](size_t from, const std::string& id, float seconds) { Item i = v[from]; i.def = SoundDef{id, false}; i.seconds = seconds; v.push_back(i); };
	const auto Rest = [&](const char* id, int count)
	{
		const size_t from = Find(id);
		for (int k = 1; k < count && from < v.size(); ++k) { Copy(from, std::string(id) + "_" + static_cast<char>('a' + k), v[from].seconds); }
	};
	for (const Takes& t : more) { Rest(t.id, t.count); }
	for (const Wanted& w : deeds)
	{
		if (Find(w.id) == v.size()) { const size_t like = Find(w.like); Copy(like < v.size() ? like : Find("clack"), w.id, w.seconds); }
		Rest(w.id, w.takes);
	}
}
std::vector<Item> MakeItems()
{
	std::vector<Item> v;
	const auto One = [&v](const std::string& id, float s, float peak, void (*f)(Mix1&, int), int arg = 0) { v.push_back({{id, false}, s, peak, f, arg}); };
	const auto Loop = [&v](const std::string& id, float s, float peak, void (*f)(Mix1&, int), int arg = 0) { v.push_back({{id, true}, s, peak, f, arg}); };
	One("toll", 9.f, 0.95f, [](Mix1& m, int) { Modes(m, 0.f, 98.f, kBell, 0.6f, 1.25f); Hiss(m, 0.f, 0.2f, 1400.f, 500.f, 0.8f, 0.6f, 0, 0.03f); Tone(m, 0.f, 0.6f, 62.f, 44.f, 0.6f, 0.2f); Room(m, 0.7f, 3.2f); });
	One("shrine", 5.f, 0.8f, [](Mix1& m, int) { Modes(m, 0.f, 392.f, kBell, 0.5f, 0.7f); Modes(m, 0.35f, 587.f, kBell, 0.28f, 0.6f); Room(m, 0.8f, 2.6f); });
	One("bell", 3.2f, 0.8f, [](Mix1& m, int) { Modes(m, 0.f, 660.f, kBell, 0.6f, 0.45f); Room(m, 0.4f, 1.6f); });
	for (size_t i = 0; i < Families().size(); ++i)
	{
		One(std::string("hit_") + Families()[i].id, 0.55f, 0.92f, [](Mix1& m, int a) { Impact(m, Families()[static_cast<size_t>(a)], false); }, static_cast<int>(i));
		One(std::string("finish_") + Families()[i].id, 1.7f, 0.97f, [](Mix1& m, int a) { Impact(m, Families()[static_cast<size_t>(a)], true); }, static_cast<int>(i));
	}
	One("swing_light", 0.26f, 0.5f, [](Mix1& m, int) { Hiss(m, 0.f, 0.24f, 1500.f, 3400.f, 2.2f, 1.f, 1); });
	One("swing_heavy", 0.42f, 0.62f, [](Mix1& m, int) { Hiss(m, 0.f, 0.40f, 520.f, 1700.f, 1.6f, 1.f, 1); Hiss(m, 0.05f, 0.3f, 180.f, 420.f, 1.4f, 0.8f, 1); });
	One("swing_huge", 0.7f, 0.75f, [](Mix1& m, int) { Hiss(m, 0.f, 0.66f, 200.f, 900.f, 1.2f, 1.f, 1); Tone(m, 0.05f, 0.5f, 70.f, 110.f, 0.25f, 0.f, 0.2f); });
	One("parry", 1.5f, 0.97f, [](Mix1& m, int) { Hiss(m, 0.f, 0.03f, 8000.f, 5000.f, 0.8f, 1.5f, 0, 0.004f); Modes(m, 0.f, 2090.f, kBlade, 0.6f, 2.2f); Modes(m, 0.f, 3135.f, kGlass, 0.35f, 1.6f); Modes(m, 0.f, 784.f, kBell, 0.12f, 0.2f); Room(m, 0.35f, 1.2f); });
	One("block", 0.5f, 0.85f, [](Mix1& m, int) { Modes(m, 0.f, 610.f, kBlade, 0.6f, 0.7f); Hiss(m, 0.f, 0.12f, 2400.f, 900.f, 1.f, 0.7f, 0, 0.02f); Tone(m, 0.f, 0.25f, 170.f, 90.f, 0.6f, 0.06f); });
	One("guard_break", 1.1f, 0.95f, [](Mix1& m, int) { Modes(m, 0.f, 310.f, kBronze, 0.6f, 1.2f); for (int i = 0; i < 9; ++i) { Hiss(m, 0.02f * static_cast<float>(i), 0.09f, 3200.f - 240.f * static_cast<float>(i), 900.f, 1.4f, 0.7f, 0, 0.02f); } Tone(m, 0.f, 0.7f, 120.f, 38.f, 1.1f, 0.18f); Room(m, 0.4f, 1.f); });
	One("hurt", 0.45f, 0.85f, [](Mix1& m, int) { Tone(m, 0.f, 0.35f, 190.f, 62.f, 1.f, 0.08f); Hiss(m, 0.f, 0.2f, 1100.f, 380.f, 0.9f, 0.8f, 0, 0.035f); });
	One("dodged", 0.5f, 0.6f, [](Mix1& m, int) { Hiss(m, 0.f, 0.34f, 900.f, 3800.f, 2.f, 1.f, 1); Tone(m, 0.05f, 0.4f, 880.f, 1318.f, 0.10f, 0.15f, 0.03f); });
	One("glint", 0.6f, 0.5f, [](Mix1& m, int) { Modes(m, 0.f, 3520.f, kGlass, 0.25f, 0.5f); Hiss(m, 0.f, 0.05f, 9000.f, 6000.f, 0.8f, 0.4f, 0, 0.003f); });
	One("dodge_perfect", 0.9f, 0.7f, [](Mix1& m, int) { Hiss(m, 0.f, 0.30f, 3600.f, 500.f, 2.f, 0.9f, 1); Modes(m, 0.04f, 1046.f, kGlass, 0.25f, 0.9f); });
	One("riposte", 1.0f, 1.f, [](Mix1& m, int) { Hiss(m, 0.f, 0.16f, 5200.f, 900.f, 2.f, 0.9f, 1); Modes(m, 0.07f, 622.f, kBronze, 0.35f, 1.f); Tone(m, 0.08f, 0.22f, 150.f, 60.f, 0.9f, 0.01f); });
	One("dodge_roll", 0.6f, 0.6f, [](Mix1& m, int) { Hiss(m, 0.f, 0.45f, 500.f, 1300.f, 1.3f, 0.8f, 1); Tone(m, 0.16f, 0.2f, 130.f, 70.f, 0.6f, 0.06f); });
	One("kill", 1.4f, 0.8f, [](Mix1& m, int) { Hiss(m, 0.f, 0.9f, 2600.f, 500.f, 1.2f, 0.5f, 0, 0.25f); Modes(m, 0.f, 523.f, kBell, 0.22f, 0.25f); Tone(m, 0.f, 0.5f, 110.f, 45.f, 0.8f, 0.12f); Room(m, 0.6f, 1.8f); });
	One("boss_down", 8.f, 0.97f, [](Mix1& m, int) { Tone(m, 0.f, 2.f, 80.f, 28.f, 1.2f, 0.6f); Modes(m, 0.1f, 73.4f, kBell, 0.6f, 1.2f); Hiss(m, 0.f, 3.f, 1800.f, 200.f, 0.8f, 0.4f, 0, 0.9f); Voices(m, 0.8f, 5.f, 146.8f, 0.5f); Voices(m, 0.8f, 5.f, 220.f, 0.35f); Room(m, 0.8f, 3.4f); });
	One("phase", 3.5f, 0.95f, [](Mix1& m, int) { Hiss(m, 0.f, 1.f, 200.f, 2600.f, 1.6f, 0.5f, 1); Modes(m, 0.9f, 110.f, kBell, 0.5f, 0.5f); Tone(m, 0.9f, 1.4f, 90.f, 32.f, 1.f, 0.4f); Voices(m, 0.6f, 2.4f, 116.5f, 0.5f, 700.f, 1200.f); Room(m, 0.6f, 2.f); });
	// One sound per body-language cue, so a warning can be heard as well as seen.
	const auto Cue = [&](int i, float s, void (*f)(Mix1&, int)) { One(std::string("cue_") + kCues[i], s, 0.8f, f, i); };
	Cue(1, 0.5f, [](Mix1& m, int) { for (int i = 0; i < 5; ++i) { Hiss(m, 0.05f * static_cast<float>(i), 0.05f, 1500.f + 260.f * static_cast<float>(i), 1700.f, 5.f, 0.8f, 0, 0.012f); } Tone(m, 0.05f, 0.4f, 330.f, 494.f, 0.25f, 0.f, 0.1f); });
	Cue(2, 0.75f, [](Mix1& m, int) { for (const float t : {0.f, 0.30f}) { Modes(m, t, 420.f, kWood, 1.f, 1.4f); Modes(m, t, 1240.f, kBronze, 0.3f, 0.5f); Tone(m, t, 0.2f, 130.f, 80.f, 0.7f, 0.05f); } });
	Cue(3, 1.8f, [](Mix1& m, int) { Modes(m, 0.f, 82.4f, kBell, 0.7f, 0.35f); Room(m, 0.4f, 1.4f); });
	Cue(4, 0.7f, [](Mix1& m, int) { for (int i = 0; i < 16; ++i) { Tone(m, 0.035f * static_cast<float>(i), 0.05f, 96.f + 2.f * static_cast<float>(i), 70.f, 0.8f, 0.02f); } Hiss(m, 0.f, 0.6f, 260.f, 420.f, 2.f, 0.6f, 1); });
	Cue(5, 1.1f, [](Mix1& m, int) { Hiss(m, 0.f, 1.05f, 500.f, 3600.f, 2.6f, 1.f, 1); });
	Cue(6, 0.9f, [](Mix1& m, int) { Tone(m, 0.f, 0.85f, 146.f, 440.f, 0.6f, 0.f, 0.2f); Tone(m, 0.f, 0.85f, 220.f, 659.f, 0.3f, 0.f, 0.25f); });
	Cue(7, 0.6f, [](Mix1& m, int) { Hiss(m, 0.f, 0.55f, 2600.f, 5200.f, 6.f, 0.9f, 1); Modes(m, 0.42f, 2600.f, kBlade, 0.3f, 0.6f); });
	Cue(8, 1.3f, [](Mix1& m, int) { Voices(m, 0.f, 1.25f, 116.5f, 1.2f, 420.f, 900.f); Voices(m, 0.f, 1.25f, 174.6f, 0.9f, 420.f, 900.f); });
	Cue(9, 0.8f, [](Mix1& m, int) { Tone(m, 0.f, 0.75f, 1500.f, 380.f, 0.6f, 0.f, 0.03f, 0.02f, 13.f); Hiss(m, 0.f, 0.7f, 3000.f, 700.f, 2.f, 0.5f, 1); });
	Cue(10, 0.8f, [](Mix1& m, int) { Hiss(m, 0.f, 0.78f, 3100.f, 4100.f, 14.f, 1.f, 1); Hiss(m, 0.f, 0.78f, 1300.f, 1500.f, 9.f, 0.7f, 1); });
	Cue(11, 0.8f, [](Mix1& m, int) { Modes(m, 0.f, 3520.f, kGlass, 0.8f, 1.2f); Modes(m, 0.06f, 4690.f, kGlass, 0.5f, 1.f); });
	Cue(12, 0.6f, [](Mix1& m, int) { for (int i = 0; i < 8; ++i) { Hiss(m, 0.03f * static_cast<float>(i), 0.05f, 2200.f + 200.f * static_cast<float>(i), 1500.f, 2.f, 0.8f, 0, 0.010f); } Hiss(m, 0.2f, 0.35f, 800.f, 2200.f, 1.4f, 0.7f, 1); });
	Cue(13, 0.9f, [](Mix1& m, int) { Hiss(m, 0.f, 0.4f, 300.f, 700.f, 1.6f, 0.5f, 1); Drum(m, 0.42f, 48.f, 1.f, 0.2f); });
	One("unblockable", 1.1f, 0.95f, [](Mix1& m, int) { for (const float f : {233.f, 247.f, 349.f, 370.f}) { Tone(m, 0.f, 1.05f, f, f * 1.18f, 0.4f, 0.f, 0.02f, 0.01f, 9.f); } Modes(m, 0.f, 932.f, kBronze, 0.6f, 0.8f); Hiss(m, 0.f, 0.9f, 900.f, 5000.f, 3.f, 0.35f, 1); });
	One("echo", 0.9f, 0.6f, [](Mix1& m, int) { Hiss(m, 0.f, 0.7f, 700.f, 2600.f, 5.f, 0.7f, 1); Tone(m, 0.f, 0.85f, 587.f, 880.f, 0.3f, 0.3f, 0.08f); Tone(m, 0.f, 0.85f, 591.f, 884.f, 0.3f, 0.3f, 0.08f); Room(m, 0.8f, 1.6f); });
	One("echo_hit", 0.9f, 0.85f, [](Mix1& m, int) { Modes(m, 0.f, 1174.f, kGlass, 0.6f, 1.2f); Hiss(m, 0.f, 0.15f, 5000.f, 1800.f, 1.2f, 0.8f, 0, 0.025f); Tone(m, 0.f, 0.3f, 180.f, 60.f, 0.6f, 0.07f); Room(m, 0.6f, 1.5f); });
	One("pincer", 0.8f, 0.8f, [](Mix1& m, int) { Hiss(m, 0.f, 0.3f, 600.f, 5200.f, 2.4f, 1.f, 1); Tone(m, 0.f, 0.32f, 294.f, 1174.f, 0.4f, 0.f, 0.05f); Modes(m, 0.29f, 1174.f, kGlass, 0.4f, 0.8f); Room(m, 0.4f, 1.2f); });
	One("awaken", 3.2f, 0.97f, [](Mix1& m, int) { Hiss(m, 0.f, 0.6f, 250.f, 4200.f, 1.6f, 0.7f, 1); Modes(m, 0.5f, 196.f, kBell, 0.5f, 0.45f); Tone(m, 0.5f, 1.2f, 98.f, 40.f, 1.f, 0.35f); for (const float f : {294.f, 440.f, 587.f}) { Voices(m, 0.45f, 2.4f, f, 0.35f, 760.f, 1300.f); } Room(m, 0.7f, 2.4f); });
	One("awaken_end", 1.6f, 0.7f, [](Mix1& m, int) { Hiss(m, 0.f, 1.2f, 3200.f, 260.f, 1.6f, 0.7f, 0, 0.4f); Tone(m, 0.f, 1.3f, 587.f, 196.f, 0.35f, 0.4f); Room(m, 0.6f, 1.8f); });
	One("swap", 0.45f, 0.65f, [](Mix1& m, int) { Hiss(m, 0.f, 0.2f, 2200.f, 4600.f, 5.f, 0.8f, 1); Modes(m, 0.14f, 1568.f, kBlade, 0.35f, 0.8f); });
	One("heal", 1.8f, 0.7f, [](Mix1& m, int) { Hiss(m, 0.f, 0.5f, 1400.f, 700.f, 3.f, 0.4f, 1); for (int i = 0; i < 4; ++i) { Modes(m, 0.35f + 0.11f * static_cast<float>(i), 440.f * std::pow(2.f, static_cast<float>(i) * 5.f / 12.f), kString, 0.3f, 4.f); } Room(m, 0.7f, 1.8f); });
	One("art", 1.2f, 0.8f, [](Mix1& m, int) { Hiss(m, 0.f, 0.6f, 500.f, 2800.f, 2.f, 0.7f, 1); Modes(m, 0.05f, 440.f, kBronze, 0.35f, 1.4f); Room(m, 0.6f, 1.6f); });
	One("mark", 0.7f, 0.6f, [](Mix1& m, int) { Modes(m, 0.f, 1760.f, kGlass, 0.5f); Modes(m, 0.12f, 1319.f, kGlass, 0.4f); });
	One("reveal", 1.3f, 0.6f, [](Mix1& m, int) { Hiss(m, 0.f, 1.1f, 1800.f, 6800.f, 7.f, 0.6f, 1); Modes(m, 0.35f, 988.f, kGlass, 0.35f, 1.6f); Room(m, 0.6f, 1.6f); });
	One("break", 1.2f, 0.92f, [](Mix1& m, int) { for (int i = 0; i < 12; ++i) { Modes(m, 0.03f * static_cast<float>(i) * m.rng.R(0.6f, 1.4f), m.rng.R(180.f, 900.f), kStone, 0.5f, 1.4f); } Hiss(m, 0.f, 0.7f, 1900.f, 350.f, 0.8f, 0.9f, 0, 0.12f); Tone(m, 0.f, 0.5f, 110.f, 40.f, 0.9f, 0.12f); });
	One("expose", 1.2f, 0.8f, [](Mix1& m, int) { Modes(m, 0.f, 523.f, kBronze, 0.5f, 1.6f); Modes(m, 0.10f, 784.f, kBronze, 0.45f, 1.6f); Modes(m, 0.20f, 1047.f, kBronze, 0.4f, 1.6f); Room(m, 0.4f, 1.2f); });
	One("ground", 1.8f, 0.97f, [](Mix1& m, int) { Tone(m, 0.f, 1.4f, 95.f, 26.f, 1.3f, 0.32f); Hiss(m, 0.f, 1.2f, 900.f, 160.f, 0.8f, 1.f, 0, 0.22f); for (int i = 0; i < 8; ++i) { Modes(m, 0.05f + 0.06f * static_cast<float>(i), m.rng.R(140.f, 420.f), kStone, 0.35f, 1.6f); } Room(m, 0.3f, 1.f); });
	One("wave", 0.9f, 0.75f, [](Mix1& m, int) { Hiss(m, 0.f, 0.85f, 420.f, 1500.f, 1.4f, 1.f, 1); Tone(m, 0.f, 0.8f, 220.f, 165.f, 0.25f, 0.3f); });
	One("volley", 0.6f, 0.7f, [](Mix1& m, int) { for (int i = 0; i < 4; ++i) { Hiss(m, 0.05f * static_cast<float>(i), 0.22f, 2600.f, 900.f, 2.5f, 0.6f, 1); Modes(m, 0.05f * static_cast<float>(i), 210.f, kString, 0.4f, 0.6f); } });
	One("rewind", 1.1f, 0.75f, [](Mix1& m, int) { Mix1 r(1.1f, m.rate, false, 5); Modes(r, 0.f, 587.f, kGlass, 0.6f, 1.6f); Hiss(r, 0.f, 0.9f, 4200.f, 600.f, 2.f, 0.6f, 0, 0.25f); for (size_t i = 0; i < m.s.size(); ++i) { m.s[i] += r.s[r.s.size() - 1 - i]; } });
	One("fear", 1.6f, 0.75f, [](Mix1& m, int) { for (const float f : {207.f, 220.f, 311.f}) { Voices(m, 0.f, 1.5f, f, 0.6f, 900.f, 1700.f); } Tone(m, 0.f, 0.3f, 55.f, 44.f, 0.8f, 0.09f); Tone(m, 0.55f, 0.3f, 55.f, 44.f, 0.8f, 0.09f); });
	One("deny", 0.28f, 0.45f, [](Mix1& m, int) { Modes(m, 0.f, 196.f, kWood, 0.8f, 2.f); Modes(m, 0.09f, 165.f, kWood, 0.8f, 2.f); });
	One("down", 4.5f, 0.85f, [](Mix1& m, int) { Modes(m, 0.f, 73.4f, kBell, 0.6f, 0.7f); Tone(m, 0.f, 1.6f, 130.f, 40.f, 0.7f, 0.5f); Hiss(m, 0.3f, 3.f, 900.f, 160.f, 1.2f, 0.4f, 1); Room(m, 0.7f, 2.8f); });
	// Movement. Twelve takes of every step, so that running never turns into a rhythm of clicks.
	const char* const floors[] = {"tile", "wood", "stone", "leaf", "ash", "snow", "water", "wire", "wet"};
	for (int f = 0; f < 9; ++f) { for (int take = 0; take < kTakes; ++take) { One(std::string("step_") + floors[f] + static_cast<char>('a' + take), f == 6 ? 0.35f : 0.2f, 0.42f, [](Mix1& m, int a) {
		const int fl = a / kTakes == 8 ? 2 : a / kTakes; const float j = m.rng.R(0.88f, 1.14f);
		switch (fl) { case 0: Modes(m, 0.f, 640.f * j, kChina, 0.5f, 0.22f); Hiss(m, 0.f, 0.07f, 1800.f * j, 900.f, 1.2f, 0.7f, 0, 0.012f); break; case 1: Modes(m, 0.f, 190.f * j, kWood, 1.f, 0.9f); Hiss(m, 0.f, 0.05f, 900.f, 400.f, 1.f, 0.5f, 0, 0.012f); break; case 2: Hiss(m, 0.f, 0.08f, 1200.f * j, 500.f, 1.f, 0.9f, 0, 0.012f); Tone(m, 0.f, 0.1f, 120.f * j, 70.f, 0.7f, 0.02f); break; case 3: for (int i = 0; i < 5; ++i) { Hiss(m, 0.02f * static_cast<float>(i), 0.05f, 3200.f * j, 1900.f, 1.4f, 0.5f, 0, 0.012f); } Tone(m, 0.f, 0.1f, 95.f, 60.f, 0.6f, 0.02f); break;
		case 4: Hiss(m, 0.f, 0.15f, 1500.f * j, 700.f, 0.9f, 0.8f, 0, 0.035f); Tone(m, 0.f, 0.1f, 85.f, 55.f, 0.5f, 0.02f); break; case 5: Hiss(m, 0.f, 0.14f, 700.f * j, 1300.f, 1.6f, 0.9f, 1); Hiss(m, 0.03f, 0.09f, 2600.f, 1900.f, 2.4f, 0.35f, 1); break; case 6: Hiss(m, 0.f, 0.28f, 900.f * j, 2200.f, 1.3f, 0.9f, 0, 0.06f); Tone(m, 0.02f, 0.14f, 380.f * j, 720.f, 0.35f, 0.04f); break; default: Modes(m, 0.f, 880.f * j, kString, 0.6f, 0.8f); break; } }, f * kTakes + take); v.back().def.id = std::string("step_") + floors[f] + "_" + static_cast<char>('a' + take); } }
	One("jump", 0.25f, 0.42f, [](Mix1& m, int) { Hiss(m, 0.f, 0.2f, 700.f, 1600.f, 1.6f, 1.f, 1); });
	One("land", 0.3f, 0.6f, [](Mix1& m, int) { Tone(m, 0.f, 0.2f, 130.f, 58.f, 1.f, 0.04f); Hiss(m, 0.f, 0.15f, 1300.f, 500.f, 0.9f, 0.6f, 0, 0.025f); });
	One("land_hard", 0.6f, 0.85f, [](Mix1& m, int) { Tone(m, 0.f, 0.45f, 110.f, 40.f, 1.2f, 0.10f); Hiss(m, 0.f, 0.4f, 1500.f, 300.f, 0.8f, 0.8f, 0, 0.06f); });
	One("roll", 0.55f, 0.6f, [](Mix1& m, int) { for (int i = 0; i < 4; ++i) { Tone(m, 0.10f * static_cast<float>(i), 0.12f, 120.f - 12.f * static_cast<float>(i), 60.f, 0.7f, 0.03f); } Hiss(m, 0.f, 0.5f, 1600.f, 600.f, 1.f, 0.5f, 1); });
	One("roll_perfect", 0.8f, 0.7f, [](Mix1& m, int) { for (int i = 0; i < 3; ++i) { Tone(m, 0.09f * static_cast<float>(i), 0.12f, 120.f, 60.f, 0.6f, 0.03f); } Hiss(m, 0.f, 0.45f, 1600.f, 3000.f, 1.4f, 0.5f, 1); Modes(m, 0.2f, 880.f, kString, 0.25f, 2.f); });
	One("vault", 0.4f, 0.55f, [](Mix1& m, int) { Hiss(m, 0.f, 0.08f, 1400.f, 700.f, 1.2f, 0.9f, 0, 0.015f); Hiss(m, 0.08f, 0.3f, 800.f, 1900.f, 1.6f, 0.7f, 1); });
	One("grab", 0.22f, 0.5f, [](Mix1& m, int) { Hiss(m, 0.f, 0.07f, 1900.f, 900.f, 1.2f, 0.9f, 0, 0.014f); Tone(m, 0.f, 0.12f, 170.f, 110.f, 0.6f, 0.025f); });
	One("kick", 0.32f, 0.65f, [](Mix1& m, int) { Tone(m, 0.f, 0.15f, 160.f, 80.f, 0.9f, 0.03f); Hiss(m, 0.f, 0.26f, 1100.f, 2500.f, 1.4f, 0.7f, 1); });
	One("slide", 0.7f, 0.5f, [](Mix1& m, int) { Hiss(m, 0.f, 0.68f, 1900.f, 800.f, 1.2f, 1.f, 1); });
	One("dash", 0.45f, 0.65f, [](Mix1& m, int) { Hiss(m, 0.f, 0.42f, 700.f, 3600.f, 1.6f, 1.f, 1); Tone(m, 0.f, 0.3f, 110.f, 220.f, 0.3f, 0.f, 0.05f); });
	One("cloud", 1.f, 0.6f, [](Mix1& m, int) { Hiss(m, 0.f, 0.95f, 400.f, 1900.f, 1.2f, 1.f, 1); Tone(m, 0.1f, 0.8f, 440.f, 660.f, 0.12f, 0.4f, 0.15f); });
	One("hook", 0.7f, 0.65f, [](Mix1& m, int) { Hiss(m, 0.f, 0.4f, 1500.f, 5200.f, 5.f, 0.9f, 1); Modes(m, 0.f, 660.f, kBell, 0.22f, 0.15f); });
	One("splash", 0.9f, 0.7f, [](Mix1& m, int) { Hiss(m, 0.f, 0.8f, 700.f, 2400.f, 0.9f, 1.f, 0, 0.18f); for (int i = 0; i < 6; ++i) { Tone(m, 0.1f + 0.07f * static_cast<float>(i), 0.09f, m.rng.R(400.f, 900.f), 1300.f, 0.2f, 0.03f); } });
	One("grip_low", 0.5f, 0.5f, [](Mix1& m, int) { for (int i = 0; i < 4; ++i) { Hiss(m, 0.09f * static_cast<float>(i), 0.07f, 2100.f, 1300.f, 3.f, 0.8f, 0, 0.018f); } });
	One("slip", 0.45f, 0.65f, [](Mix1& m, int) { Hiss(m, 0.f, 0.42f, 2400.f, 700.f, 1.8f, 1.f, 1); Tone(m, 0.f, 0.35f, 300.f, 140.f, 0.3f, 0.1f); });
	// Interface: wood, paper and one small bell.
	One("ui_move", 0.09f, 0.25f, [](Mix1& m, int) { Modes(m, 0.f, 980.f, kWood, 0.8f, 0.5f); });
	One("ui_ok", 0.35f, 0.4f, [](Mix1& m, int) { Modes(m, 0.f, 740.f, kWood, 0.8f); Modes(m, 0.02f, 1480.f, kGlass, 0.25f, 0.5f); });
	One("ui_back", 0.2f, 0.35f, [](Mix1& m, int) { Modes(m, 0.f, 520.f, kWood, 0.8f); Hiss(m, 0.f, 0.12f, 2600.f, 1500.f, 1.5f, 0.3f, 1); });
	One("skill", 2.4f, 0.75f, [](Mix1& m, int) { Hiss(m, 0.f, 0.35f, 2800.f, 1200.f, 2.f, 0.4f, 1); Modes(m, 0.1f, 587.f, kBell, 0.4f, 0.4f); Modes(m, 0.28f, 880.f, kBell, 0.35f, 0.4f); Room(m, 0.7f, 2.f); });
	One("note", 1.2f, 0.5f, [](Mix1& m, int) { Modes(m, 0.f, 880.f, kString, 0.5f, 3.f); Modes(m, 0.12f, 1175.f, kString, 0.4f, 3.f); Room(m, 0.5f, 1.2f); });
	One("level", 2.6f, 0.75f, [](Mix1& m, int) { for (int i = 0; i < 4; ++i) { Modes(m, 0.13f * static_cast<float>(i), 293.7f * std::pow(2.f, (i == 0 ? 0.f : i == 1 ? 5.f : i == 2 ? 7.f : 12.f) / 12.f), kBell, 0.35f, 0.4f); } Room(m, 0.7f, 2.2f); });
	One("quest", 3.f, 0.75f, [](Mix1& m, int) { Flute(m, 0.f, 0.4f, 587.f, 0.3f); Flute(m, 0.5f, 1.3f, 880.f, 0.3f); Modes(m, 0.5f, 293.7f, kBell, 0.35f, 0.5f); Room(m, 0.8f, 2.2f); });
	One("talk", 0.5f, 0.35f, [](Mix1& m, int) { Voices(m, 0.f, 0.22f, 165.f, 1.f, 560.f, 1500.f); Voices(m, 0.2f, 0.24f, 147.f, 0.9f, 700.f, 1200.f); });
	One("meow", 0.7f, 0.45f, [](Mix1& m, int) { Voices(m, 0.f, 0.65f, 560.f, 1.f, 1100.f, 2300.f); Tone(m, 0.f, 0.6f, 620.f, 480.f, 0.4f, 0.f, 0.08f, 0.02f, 6.f); });
	Loop("slide_loop", 2.f, 0.4f, [](Mix1& m, int) { for (int i = 0; i < 20; ++i) { Hiss(m, 0.1f * static_cast<float>(i), 0.2f, 1400.f, 1100.f, 1.2f, 0.8f, 1); } });
	Loop("rush_loop", 4.f, 0.5f, [](Mix1& m, int) { for (int i = 0; i < 8; ++i) { Hiss(m, 0.5f * static_cast<float>(i), 1.f, 600.f, 900.f, 1.f, 0.9f, 1); } });
	for (int r = 0; r < 6; ++r) { Loop(std::string("air_") + kLands[r], 16.f, 0.5f, [](Mix1& m, int a) { Weather(m, a); }, r); }
	for (int r = 0; r < 6; ++r) { Loop(std::string("walk_") + kLands[r], 64.f * 60.f / kLand[r].bpm, 0.62f, [](Mix1& m, int a) { m.rng = Rng(kLand[a].seed); Wander(m, kLand[a]); }, r); }
	for (int r = 0; r < 6; ++r) { Loop(std::string("fight_") + kLands[r], 64.f * 60.f / (kLand[r].bpm + 50.f), 0.75f, [](Mix1& m, int a) { m.rng = Rng(kLand[a].seed + 100u); Fight(m, kLand[a], false); }, r); }
	for (int r = 0; r < 6; ++r) { Loop(std::string("boss_") + kLands[r], 64.f * 60.f / (kLand[r].bpm + 72.f), 0.8f, [](Mix1& m, int a) { m.rng = Rng(kLand[a].seed + 200u); Fight(m, kLand[a], true); }, r); }
	Loop("title", 48.f, 0.6f, [](Mix1& m, int) { const Land& l = kLand[0]; for (int i = 0; i < 4; ++i) { const float t = 12.f * static_cast<float>(i); Modes(m, t, l.root * 0.6674f, kBell, 0.35f, 1.f); Voices(m, t, 11.6f, l.root * (i % 2 ? 0.7492f : 1.f), 0.3f); const int tune[4][5] = {{5, 7, 6, 4, 5}, {5, 8, 7, 6, 7}, {9, 8, 7, 6, 4}, {5, 4, 3, 4, 5}}; float at = t + 2.f; for (int k = 0; k < 5; ++k) { const float len = k == 4 ? 2.8f : (k % 2 ? 0.9f : 1.4f); Flute(m, at, len, Note(l, tune[i][k]), 0.24f); Pluck(m, at, Note(l, tune[i][k] - 5), 0.4f, 2.6f); at += len + 0.12f; } } Room(m, 0.9f, 3.2f); });
	// The horse and the elements. Added last, so that every sound before them keeps its own dice.
	One("whistle", 1.3f, 0.7f, [](Mix1& m, int) { Tone(m, 0.f, 0.20f, 1480.f, 2350.f, 0.8f, 0.f, 0.02f, 0.006f, 7.f); Tone(m, 0.24f, 0.46f, 2350.f, 1620.f, 0.9f, 0.f, 0.03f, 0.012f, 6.f); Hiss(m, 0.f, 0.72f, 2600.f, 2100.f, 4.f, 0.10f, 1); Room(m, 0.7f, 1.8f); });
	for (int take = 0; take < kTakes; ++take)
	{
		One(std::string("hoof_") + static_cast<char>('a' + take), 0.32f, 0.62f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Modes(m, 0.f, 330.f * j, kStone, 0.9f, 0.55f); Modes(m, 0.f, 1180.f * j, kWood, 0.45f, 0.35f); Tone(m, 0.f, 0.14f, 128.f * j, 62.f, 0.9f, 0.03f); Hiss(m, 0.f, 0.07f, 2400.f * j, 900.f, 1.1f, 0.6f, 0, 0.010f); });
		One(std::string("hoof_soft_") + static_cast<char>('a' + take), 0.34f, 0.62f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Tone(m, 0.f, 0.22f, 104.f * j, 46.f, 1.1f, 0.05f); Hiss(m, 0.f, 0.13f, 900.f * j, 360.f, 0.9f, 0.7f, 0, 0.026f); });
		One(std::string("hoof_wet_") + static_cast<char>('a' + take), 0.5f, 0.66f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Modes(m, 0.f, 300.f * j, kStone, 0.6f, 0.5f); Tone(m, 0.f, 0.14f, 120.f * j, 58.f, 0.8f, 0.03f); Hiss(m, 0.01f, 0.42f, 1500.f * j, 3400.f, 0.9f, 0.7f, 0, 0.08f); });
	}
	One("snort", 0.9f, 0.6f, [](Mix1& m, int) { for (int i = 0; i < 11; ++i) { Hiss(m, 0.045f * static_cast<float>(i), 0.05f, 620.f + 26.f * static_cast<float>(i), 460.f, 1.6f, 1.f - 0.07f * static_cast<float>(i), 0, 0.020f); } Hiss(m, 0.f, 0.7f, 1100.f, 500.f, 1.1f, 0.4f, 1); });
	One("mount", 0.7f, 0.6f, [](Mix1& m, int) { Hiss(m, 0.f, 0.3f, 700.f, 1900.f, 1.5f, 0.7f, 1); for (int i = 0; i < 5; ++i) { Hiss(m, 0.26f + 0.035f * static_cast<float>(i), 0.05f, 420.f + 60.f * static_cast<float>(i), 380.f, 7.f, 0.9f, 0, 0.02f); } Modes(m, 0.3f, 1900.f, kBronze, 0.12f, 0.3f); Tone(m, 0.28f, 0.2f, 110.f, 60.f, 0.7f, 0.05f); });
	One("thunder", 2.6f, 0.97f, [](Mix1& m, int) { for (int i = 0; i < 14; ++i) { Hiss(m, 0.010f * static_cast<float>(i) * m.rng.R(0.5f, 1.5f), 0.05f, m.rng.R(2600.f, 8800.f), 1400.f, 0.8f, 1.3f, 0, 0.007f); } Hiss(m, 0.03f, 2.2f, 520.f, 90.f, 0.7f, 0.9f, 0, 0.45f); Tone(m, 0.02f, 1.6f, 74.f, 30.f, 1.1f, 0.4f); Room(m, 0.4f, 1.6f); });
	One("arc", 0.5f, 0.75f, [](Mix1& m, int) { for (int i = 0; i < 12; ++i) { Hiss(m, 0.022f * static_cast<float>(i) * m.rng.R(0.6f, 1.4f), 0.03f, m.rng.R(3000.f, 9000.f), 2600.f, 1.4f, 1.f, 0, 0.005f); } Tone(m, 0.f, 0.3f, 118.f, 112.f, 0.4f, 0.1f); });
	One("fire", 1.5f, 0.92f, [](Mix1& m, int) { Hiss(m, 0.f, 0.5f, 260.f, 1500.f, 0.8f, 1.f, 1); Hiss(m, 0.12f, 1.3f, 1200.f, 300.f, 0.8f, 0.9f, 0, 0.35f); for (int i = 0; i < 16; ++i) { Hiss(m, 0.2f + 0.07f * static_cast<float>(i), 0.04f, m.rng.R(1200.f, 3600.f), 900.f, 1.6f, m.rng.R(0.2f, 0.6f), 0, 0.008f); } Tone(m, 0.05f, 0.7f, 96.f, 48.f, 0.8f, 0.2f); });
	One("frost", 1.6f, 0.85f, [](Mix1& m, int) { Hiss(m, 0.f, 0.8f, 5200.f, 2200.f, 2.2f, 0.8f, 1); for (int i = 0; i < 9; ++i) { Modes(m, 0.05f + 0.05f * static_cast<float>(i), m.rng.R(1700.f, 4200.f), kGlass, 0.30f, 1.1f); } Tone(m, 0.f, 0.6f, 320.f, 180.f, 0.3f, 0.2f); Room(m, 0.5f, 1.6f); });
	One("gale", 1.4f, 0.85f, [](Mix1& m, int) { Hiss(m, 0.f, 1.3f, 280.f, 1700.f, 1.f, 1.f, 1); Hiss(m, 0.05f, 1.f, 900.f, 3600.f, 2.6f, 0.45f, 1); Modes(m, 0.1f, 1319.f, kGlass, 0.10f, 1.4f); Modes(m, 0.22f, 1760.f, kGlass, 0.08f, 1.4f); Room(m, 0.4f, 1.2f); });
	One("react", 1.5f, 0.95f, [](Mix1& m, int) { Tone(m, 0.f, 0.9f, 130.f, 34.f, 1.2f, 0.18f); Hiss(m, 0.f, 0.8f, 3400.f, 500.f, 0.8f, 1.f, 0, 0.12f); Modes(m, 0.f, 740.f, kGlass, 0.35f, 1.4f); Room(m, 0.4f, 1.4f); });
	// Stealth. Four states a player can tell apart with closed eyes: a question, a shout, a slow search and a sigh.
	One("doubt", 0.8f, 0.55f, [](Mix1& m, int) { Modes(m, 0.f, 392.f, kWood, 0.8f, 0.5f); Modes(m, 0.17f, 523.f, kWood, 0.7f, 0.6f); Tone(m, 0.17f, 0.4f, 523.f, 560.f, 0.18f, 0.f, 0.03f); });
	One("spotted", 0.9f, 0.85f, [](Mix1& m, int) { for (int i = 0; i < 3; ++i) { Modes(m, 0.075f * static_cast<float>(i), 330.f * (1.f + 0.335f * static_cast<float>(i)), kStone, 1.f, 0.5f); } Tone(m, 0.f, 0.5f, 196.f, 392.f, 0.9f, 0.25f); Hiss(m, 0.f, 0.3f, 1800.f, 3200.f, 1.2f, 0.6f, 1); });
	One("lost", 1.4f, 0.5f, [](Mix1& m, int) { Tone(m, 0.f, 0.6f, 330.f, 262.f, 0.5f, 0.f, 0.05f); Tone(m, 0.4f, 0.8f, 262.f, 196.f, 0.5f, 0.f, 0.05f); Modes(m, 0.f, 262.f, kWood, 0.4f, 0.7f); });
	One("found", 0.9f, 0.6f, [](Mix1& m, int) { Tone(m, 0.f, 0.34f, 174.f, 233.f, 0.9f, 0.15f, 0.02f); Modes(m, 0.f, 87.f, kStone, 0.9f, 0.8f); });
	One("takedown", 0.8f, 0.6f, [](Mix1& m, int) { Hiss(m, 0.f, 0.16f, 500.f, 1500.f, 1.2f, 0.7f, 1); Tone(m, 0.05f, 0.2f, 112.f, 52.f, 1.f, 0.1f); Hiss(m, 0.26f, 0.3f, 420.f, 240.f, 0.9f, 0.6f, 0); Tone(m, 0.30f, 0.18f, 74.f, 42.f, 0.8f, 0.05f); });
	One("toss", 0.35f, 0.35f, [](Mix1& m, int) { Hiss(m, 0.f, 0.26f, 900.f, 2400.f, 2.f, 0.8f, 1); });
	One("clack", 0.6f, 0.75f, [](Mix1& m, int) { float t = 0.f, gap = 0.15f, gain = 1.f; for (int i = 0; i < 5; ++i) { Modes(m, t, 1450.f * (1.f + 0.09f * static_cast<float>(i % 3)), kStone, gain, 0.28f); Hiss(m, t, 0.02f, 3200.f, 2200.f, 1.f, 0.6f * gain, 0); t += gap; gap *= 0.62f; gain *= 0.6f; } });
	One("alarm", 1.1f, 0.9f, [](Mix1& m, int) { for (int i = 0; i < 4; ++i) { Modes(m, 0.24f * static_cast<float>(i), 587.f, kBell, 0.8f, 0.7f); Hiss(m, 0.24f * static_cast<float>(i), 0.02f, 3000.f, 2000.f, 1.f, 0.4f, 0); } });
	// The western lands of the second shore: air, a walk, a fight and a boss each, and what their ground says to a boot.
	for (int r = 6; r < 9; ++r)
	{
		Loop(std::string("air_") + kLands[r], 16.f, 0.5f, [](Mix1& m, int a) { Weather(m, a); }, r);
		Loop(std::string("walk_") + kLands[r], 64.f * 60.f / kLand[r].bpm, 0.62f, [](Mix1& m, int a) { m.rng = Rng(kLand[a].seed); Local(m, kLand[a], a); Wander(m, kLand[a]); }, r);
		Loop(std::string("fight_") + kLands[r], 64.f * 60.f / (kLand[r].bpm + 50.f), 0.75f, [](Mix1& m, int a) { m.rng = Rng(kLand[a].seed + 100u); LocalFight(m, a); Fight(m, kLand[a], false); }, r);
		Loop(std::string("boss_") + kLands[r], 64.f * 60.f / (kLand[r].bpm + 72.f), 0.8f, [](Mix1& m, int a) { m.rng = Rng(kLand[a].seed + 200u); LocalFight(m, a); Fight(m, kLand[a], true); }, r);
	}
	// The eastern lands of the second shore: air, a walk, a fight and a guardian each, and what their ground says to a boot.
	for (int r = 9; r < 12; ++r)
	{
		Loop(std::string("air_") + kLands[r], 18.f, 0.5f, [](Mix1& m, int a) { EastWeather(m, a); }, r);
		Loop(std::string("walk_") + kLands[r], (r == 9 ? 60.f : 64.f) * 60.f / kLand[r].bpm, 0.62f, [](Mix1& m, int a) { m.rng = Rng(kLand[a].seed); a == 9 ? Cradle(m, kLand[a]) : a == 10 ? Reflection(m, kLand[a]) : Tally(m, kLand[a]); }, r);
		Loop(std::string("fight_") + kLands[r], 64.f * 60.f / (kLand[r].bpm + (r == 9 ? 34.f : 58.f)), 0.75f, [](Mix1& m, int a) { m.rng = Rng(kLand[a].seed + 100u); EastFight(m, kLand[a], a, false); }, r);
		Loop(std::string("boss_") + kLands[r], 64.f * 60.f / (kLand[r].bpm + (r == 9 ? 52.f : 78.f)), 0.8f, [](Mix1& m, int a) { m.rng = Rng(kLand[a].seed + 200u); EastFight(m, kLand[a], a, true); }, r);
	}
	for (int take = 0; take < kTakes; ++take)
	{
		const char c = static_cast<char>('a' + take);
		One(std::string("step_mud_") + c, 0.3f, 0.42f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Tone(m, 0.f, 0.12f, 96.f * j, 58.f, 0.7f, 0.03f); Hiss(m, 0.f, 0.10f, 620.f * j, 300.f, 1.1f, 0.9f, 0, 0.022f); Hiss(m, 0.09f, 0.12f, 900.f * j, 1900.f, 2.2f, 0.4f, 1); });
		One(std::string("step_sand_") + c, 0.26f, 0.38f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Hiss(m, 0.f, 0.20f, 2600.f * j, 1500.f, 1.1f, 0.9f, 1); Tone(m, 0.f, 0.08f, 88.f * j, 60.f, 0.4f, 0.02f); });
		One(std::string("step_grit_") + c, 0.22f, 0.42f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); for (int i = 0; i < 6; ++i) { Modes(m, 0.013f * static_cast<float>(i) * m.rng.R(0.5f, 1.5f), m.rng.R(900.f, 2400.f), kStone, 0.32f, 0.5f); } Tone(m, 0.f, 0.1f, 128.f * j, 74.f, 0.7f, 0.02f); });
		One(std::string("step_grass_") + c, 0.26f, 0.4f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Tone(m, 0.f, 0.10f, 118.f * j, 66.f, 0.6f, 0.03f); Modes(m, 0.004f, 240.f * j, kWood, 0.30f, 0.6f); Hiss(m, 0.f, 0.12f, 2700.f * j, 1700.f, 1.2f, 0.30f, 1); });
		One(std::string("step_root_") + c, 0.26f, 0.4f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Tone(m, 0.f, 0.10f, 118.f * j, 66.f, 0.6f, 0.03f); Modes(m, 0.004f, 240.f * j, kWood, 0.30f, 0.6f); Hiss(m, 0.f, 0.12f, 2700.f * j, 1700.f, 1.2f, 0.30f, 1); });
		One(std::string("step_salt_") + c, 0.24f, 0.4f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); for (int i = 0; i < 9; ++i) { Hiss(m, 0.011f * static_cast<float>(i) * m.rng.R(0.6f, 1.4f), 0.03f, 4300.f * j, 2900.f, 2.4f, 0.6f, 0, 0.007f); } Tone(m, 0.f, 0.08f, 104.f * j, 68.f, 0.4f, 0.02f); });
		One(std::string("step_silt_") + c, 0.28f, 0.4f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Tone(m, 0.f, 0.11f, 90.f * j, 56.f, 0.6f, 0.03f); Hiss(m, 0.f, 0.09f, 760.f * j, 380.f, 1.f, 0.7f, 0, 0.02f); for (int i = 0; i < 3; ++i) { Hiss(m, 0.07f + 0.04f * static_cast<float>(i), 0.05f, 2300.f, 3000.f, 1.5f, 0.28f, 0, 0.012f); } });
	}
	// Wood under load, a drum that lets go, and the desert's wind when it means it.
	One("winch", 1.8f, 0.7f, [](Mix1& m, int) { Modes(m, 0.f, 210.f, kWood, 0.9f, 1.4f); Modes(m, 0.05f, 415.f, kBronze, 0.25f, 0.6f); for (int i = 0; i < 13; ++i) { Modes(m, 0.22f + 0.11f * static_cast<float>(i), 720.f + 16.f * static_cast<float>(i % 3), kWood, 0.34f, 0.7f); } Hiss(m, 0.2f, 1.4f, 240.f, 330.f, 9.f, 0.9f, 1); });
	// A city that remembers: two people in the next street hum the ferry song. A city that does not: a bar slides home, and a bolt after it.
	One("song", 7.6f, 0.62f, [](Mix1& m, int) { const float f[7] = {220.f, 261.6f, 293.7f, 261.6f, 220.f, 196.f, 220.f}, at[7] = {0.05f, 0.85f, 1.55f, 2.9f, 3.65f, 4.4f, 5.15f}, held[7] = {0.9f, 0.8f, 1.5f, 0.85f, 0.85f, 0.9f, 2.0f}; for (int i = 0; i < 7; ++i) { Voices(m, at[i], held[i], f[i], 0.5f, 430.f, 860.f); if (i > 1) { Voices(m, at[i] + 0.06f, held[i], f[i] * 0.5f, 0.28f, 380.f, 700.f); } } Room(m, 0.5f, 2.2f); });
	One("bolt", 1.5f, 0.75f, [](Mix1& m, int) { Hiss(m, 0.f, 0.34f, 380.f, 620.f, 1.6f, 0.5f, 1); Modes(m, 0.33f, 150.f, kWood, 0.9f, 0.5f); Modes(m, 0.62f, 940.f, kBronze, 0.22f, 0.12f); Modes(m, 0.74f, 205.f, kWood, 0.7f, 0.4f); Room(m, 0.35f, 0.8f); });
	One("gust", 2.6f, 0.75f, [](Mix1& m, int) { Hiss(m, 0.f, 2.5f, 300.f, 1300.f, 1.f, 1.f, 1); Hiss(m, 0.3f, 2.f, 4200.f, 6400.f, 2.2f, 0.35f, 1); for (int i = 0; i < 9; ++i) { Hiss(m, 0.5f + 0.14f * static_cast<float>(i) * m.rng.R(0.8f, 1.2f), 0.10f, 800.f, 380.f, 1.f, 0.5f, 0, 0.025f); } });
	// What comes along a road before it is seen. Far sounds have lost their edge, near ones have not.
	One("gallop", 2.6f, 0.75f, [](Mix1& m, int) { for (int i = 0; i < 6; ++i) { for (int k = 0; k < 3; ++k) { const float t = 0.40f * static_cast<float>(i) + 0.095f * static_cast<float>(k), a = (k == 2 ? 1.f : 0.7f) * (0.55f + 0.09f * static_cast<float>(i)); Tone(m, t, 0.12f, 112.f * m.rng.R(0.9f, 1.1f), 52.f, a, 0.035f); Hiss(m, t, 0.07f, 780.f, 300.f, 0.9f, 0.5f * a, 0, 0.02f); } } Room(m, 0.35f, 1.f); });
	One("birds", 2.f, 0.5f, [](Mix1& m, int) { for (int b = 0; b < 5; ++b) { const float at = 0.09f * static_cast<float>(b) * m.rng.R(0.6f, 1.4f), gap = m.rng.R(0.075f, 0.105f); for (int i = 0; i < 13; ++i) { Hiss(m, at + gap * static_cast<float>(i), 0.05f, 1500.f * m.rng.R(0.8f, 1.2f), 800.f, 1.1f, 0.7f / (1.f + 0.16f * static_cast<float>(i)), 1); } } for (int i = 0; i < 4; ++i) { Tone(m, 0.2f + 0.31f * static_cast<float>(i), 0.13f, m.rng.R(1100.f, 1500.f), 860.f, 0.28f, 0.05f, 0.01f, 0.05f, 28.f); } Room(m, 0.4f, 1.2f); });
	One("harness", 2.4f, 0.5f, [](Mix1& m, int) { for (int i = 0; i < 5; ++i) { const float t = 0.46f * static_cast<float>(i); Modes(m, t, 1568.f, kBell, 0.4f, 0.10f); Modes(m, t + 0.19f, 1760.f * m.rng.R(0.99f, 1.01f), kBell, 0.25f, 0.08f); Tone(m, t + 0.03f, 0.08f, 96.f, 60.f, 0.3f, 0.03f); } Room(m, 0.4f, 1.3f); });
	One("howl", 3.4f, 0.6f, [](Mix1& m, int) { Tone(m, 0.f, 0.7f, 290.f, 520.f, 0.7f, 0.f, 0.12f, 0.004f, 5.f); Tone(m, 0.68f, 1.3f, 520.f, 505.f, 0.7f, 0.f, 0.02f, 0.012f, 5.5f); Tone(m, 1.95f, 0.8f, 500.f, 330.f, 0.6f, 0.35f, 0.02f, 0.01f, 5.f); Tone(m, 1.1f, 1.5f, 392.f, 610.f, 0.3f, 0.6f, 0.2f, 0.01f, 6.f); Voices(m, 0.1f, 2.2f, 262.f, 0.25f, 700.f, 1100.f); Room(m, 0.9f, 2.6f); });
	One("humming", 3.6f, 0.45f, [](Mix1& m, int) { const float tune[5] = {294.f, 349.f, 330.f, 262.f, 294.f}; for (int i = 0; i < 5; ++i) { Voices(m, 0.6f * static_cast<float>(i), 0.75f, tune[i], 0.5f, 380.f, 820.f); Tone(m, 0.6f * static_cast<float>(i), 0.7f, tune[i] * 2.f, tune[i] * 2.f, 0.08f, 0.f, 0.15f, 0.01f, 4.5f); } Room(m, 0.8f, 2.4f); });
	One("horn", 2.8f, 0.7f, [](Mix1& m, int) { for (int k = 1; k < 7; ++k) { const float f = 147.f * static_cast<float>(k), a = 0.6f / static_cast<float>(k); Tone(m, 0.f, 0.5f, f * 0.96f, f, a, 0.f, 0.06f); Tone(m, 0.48f, 1.7f, f * 1.335f, f * 1.33f, a, 0.9f, 0.05f, 0.004f, 5.f); } Room(m, 0.7f, 2.2f); });
	One("storm", 5.5f, 0.85f, [](Mix1& m, int) { Hiss(m, 0.f, 5.f, 260.f, 60.f, 0.6f, 1.f, 0, 1.3f); for (int i = 0; i < 9; ++i) { const float t = 0.38f * static_cast<float>(i) * m.rng.R(0.5f, 1.3f); Hiss(m, t, 1.2f, m.rng.R(170.f, 420.f), 70.f, 0.7f, m.rng.R(0.4f, 1.f), 1); Tone(m, t, 0.9f, m.rng.R(44.f, 66.f), 30.f, 0.5f, 0.4f, 0.04f); } Room(m, 0.5f, 3.f); });
	One("musket", 1.9f, 0.97f, [](Mix1& m, int) { Hiss(m, 0.f, 0.05f, 6000.f, 1800.f, 0.7f, 1.6f, 0, 0.006f); Tone(m, 0.f, 0.35f, 150.f, 38.f, 1.4f, 0.07f); Hiss(m, 0.f, 0.9f, 1300.f, 240.f, 0.7f, 1.f, 0, 0.11f); Hiss(m, 0.24f, 0.8f, 700.f, 200.f, 0.7f, 0.35f, 0, 0.2f); Room(m, 0.7f, 2.4f); });
	// Bows, crossbows and muskets. Wood under load, a string let go, iron catching, powder, and one shot that carries for miles.
	One("string_pull", 0.5f, 0.32f, [](Mix1& m, int) { for (int i = 0; i < 9; ++i) { Hiss(m, 0.045f * static_cast<float>(i) * m.rng.R(0.85f, 1.15f), 0.03f, 520.f + 45.f * static_cast<float>(i), 380.f, 6.f, 0.4f + 0.06f * static_cast<float>(i), 0, 0.012f); } Tone(m, 0.f, 0.42f, 118.f, 156.f, 0.25f, 0.f, 0.12f); });
	One("string_loose", 0.5f, 0.7f, [](Mix1& m, int) { Modes(m, 0.f, 196.f, kString, 1.f, 0.7f); Hiss(m, 0.f, 0.03f, 2600.f, 1200.f, 1.2f, 1.f, 0, 0.007f); Hiss(m, 0.02f, 0.2f, 3400.f, 1300.f, 2.6f, 0.4f, 0, 0.06f); Tone(m, 0.f, 0.12f, 140.f, 90.f, 0.6f, 0.03f); });
	One("string_deep", 0.75f, 0.82f, [](Mix1& m, int) { Modes(m, 0.f, 98.f, kString, 1.f, 1.1f); Hiss(m, 0.f, 0.035f, 1900.f, 800.f, 1.f, 1.f, 0, 0.009f); Hiss(m, 0.02f, 0.4f, 2400.f, 700.f, 2.2f, 0.5f, 0, 0.11f); Tone(m, 0.f, 0.3f, 88.f, 52.f, 1.f, 0.06f); });
	One("latch", 0.45f, 0.8f, [](Mix1& m, int) { Hiss(m, 0.f, 0.012f, 4200.f, 2600.f, 1.f, 1.f, 0, 0.003f); Modes(m, 0.f, 1320.f, kBronze, 0.35f, 0.14f); Modes(m, 0.012f, 165.f, kWood, 1.f, 0.8f); Modes(m, 0.012f, 247.f, kString, 0.7f, 0.6f); Tone(m, 0.012f, 0.12f, 150.f, 70.f, 0.8f, 0.03f); });
	One("winding", 0.75f, 0.5f, [](Mix1& m, int) { for (int i = 0; i < 7; ++i) { const float t = 0.09f * static_cast<float>(i); Modes(m, t, 1650.f + 60.f * static_cast<float>(i), kBronze, 0.5f, 0.06f); Hiss(m, t, 0.012f, 3600.f, 2400.f, 1.2f, 0.5f, 0, 0.003f); } for (int i = 0; i < 6; ++i) { Hiss(m, 0.1f * static_cast<float>(i), 0.1f, 340.f + 40.f * static_cast<float>(i), 420.f, 5.f, 0.5f, 1); } });
	One("bolt_seat", 0.35f, 0.45f, [](Mix1& m, int) { Hiss(m, 0.f, 0.16f, 1500.f, 2100.f, 3.f, 0.5f, 1); Modes(m, 0.17f, 720.f, kWood, 0.9f, 1.f); Hiss(m, 0.17f, 0.012f, 3200.f, 2200.f, 1.f, 0.6f, 0, 0.003f); });
	One("powder", 0.7f, 0.32f, [](Mix1& m, int) { Hiss(m, 0.f, 0.02f, 2100.f, 1500.f, 2.f, 0.8f, 0, 0.005f); Hiss(m, 0.08f, 0.52f, 4600.f, 6200.f, 1.6f, 0.5f, 1); for (int i = 0; i < 26; ++i) { Hiss(m, 0.1f + 0.018f * static_cast<float>(i), 0.012f, m.rng.R(3200.f, 7600.f), 3000.f, 2.f, 0.35f, 0, 0.003f); } });
	One("ball", 0.4f, 0.45f, [](Mix1& m, int) { for (int i = 0; i < 5; ++i) { Modes(m, 0.055f * static_cast<float>(i), 880.f - 90.f * static_cast<float>(i), kBronze, 0.55f, 0.08f); } Tone(m, 0.24f, 0.1f, 180.f, 110.f, 0.7f, 0.03f); });
	One("ram", 0.75f, 0.5f, [](Mix1& m, int) { for (int i = 0; i < 3; ++i) { const float t = 0.24f * static_cast<float>(i); Hiss(m, t, 0.13f, 1300.f, 2100.f, 3.f, 0.6f, 1); Modes(m, t + 0.12f, 420.f + 40.f * static_cast<float>(i), kWood, 0.9f, 0.9f); Tone(m, t + 0.12f, 0.09f, 150.f, 90.f, 0.8f, 0.025f); } });
	One("ready", 0.35f, 0.6f, [](Mix1& m, int) { Modes(m, 0.f, 1480.f, kBronze, 0.5f, 0.10f); Modes(m, 0.075f, 1110.f, kBronze, 0.8f, 0.13f); Hiss(m, 0.075f, 0.014f, 3800.f, 2600.f, 1.f, 0.9f, 0, 0.003f); Tone(m, 0.075f, 0.08f, 190.f, 120.f, 0.5f, 0.02f); });
	One("report", 2.6f, 0.98f, [](Mix1& m, int) { Hiss(m, 0.f, 0.05f, 3600.f, 1200.f, 0.6f, 0.5f, 0, 0.012f); Hiss(m, 0.045f, 0.5f, 2600.f, 260.f, 0.6f, 1.6f, 0, 0.05f); Tone(m, 0.045f, 0.7f, 120.f, 34.f, 1.6f, 0.13f); Hiss(m, 0.10f, 2.2f, 620.f, 120.f, 0.7f, 0.5f, 0, 0.5f); for (int i = 1; i < 4; ++i) { Hiss(m, 0.24f * static_cast<float>(i) * m.rng.R(0.9f, 1.2f), 0.4f, 900.f, 240.f, 0.8f, 0.34f / static_cast<float>(i), 0, 0.09f); } Room(m, 0.55f, 2.6f); });
	One("whirl", 0.55f, 0.32f, [](Mix1& m, int) { for (int i = 0; i < 3; ++i) { Hiss(m, 0.17f * static_cast<float>(i), 0.2f, 420.f, 760.f, 3.f, 0.8f, 1); } });
	One("blow", 0.3f, 0.36f, [](Mix1& m, int) { Hiss(m, 0.f, 0.06f, 900.f, 2600.f, 1.2f, 1.f, 0, 0.02f); Hiss(m, 0.02f, 0.2f, 2800.f, 4200.f, 3.f, 0.4f, 0, 0.05f); });
	One("stick", 0.45f, 0.62f, [](Mix1& m, int) { Modes(m, 0.f, 230.f, kWood, 1.f, 0.7f); Hiss(m, 0.f, 0.02f, 1800.f, 700.f, 1.f, 1.f, 0, 0.005f); Tone(m, 0.01f, 0.36f, 62.f, 58.f, 0.35f, 0.1f, 0.01f, 0.3f, 24.f); });
	One("clatter", 0.6f, 0.45f, [](Mix1& m, int) { float t = 0.f; for (int i = 0; i < 6; ++i) { Modes(m, t, m.rng.R(1300.f, 2300.f), i % 2 ? kWood : kBronze, 0.8f / (1.f + 0.5f * static_cast<float>(i)), i % 2 ? 1.f : 0.16f); Hiss(m, t, 0.012f, 3600.f, 2400.f, 1.f, 0.4f, 0, 0.003f); t += 0.12f / (1.f + 0.4f * static_cast<float>(i)); } });
	One("dry", 0.2f, 0.4f, [](Mix1& m, int) { Hiss(m, 0.f, 0.012f, 3400.f, 2200.f, 1.f, 1.f, 0, 0.003f); Modes(m, 0.f, 940.f, kBronze, 0.5f, 0.06f); });
	One("gather", 0.35f, 0.38f, [](Mix1& m, int) { Hiss(m, 0.f, 0.12f, 1200.f, 2000.f, 2.f, 0.6f, 1); for (int i = 0; i < 3; ++i) { Modes(m, 0.1f + 0.05f * static_cast<float>(i), 820.f + 130.f * static_cast<float>(i), kWood, 0.7f, 0.8f); } });
	ReedSounds(v);
	// The four late elements, what the powers raise, and the places that answer them.
	One("flood", 1.6f, 0.9f, [](Mix1& m, int) { Hiss(m, 0.f, 0.9f, 380.f, 1500.f, 0.7f, 1.f, 1); Hiss(m, 0.18f, 1.3f, 1700.f, 420.f, 0.8f, 0.8f, 0, 0.36f); Tone(m, 0.f, 0.8f, 92.f, 44.f, 0.9f, 0.24f); for (int i = 0; i < 10; ++i) { const float f = m.rng.R(420.f, 1100.f); Tone(m, 0.35f + 0.09f * static_cast<float>(i), 0.07f, f, f * 1.7f, 0.16f, 0.03f); } });
	One("heave", 1.4f, 0.95f, [](Mix1& m, int) { Tone(m, 0.f, 0.9f, 58.f, 38.f, 1.3f, 0.3f, 0.02f); for (int i = 0; i < 12; ++i) { const float t = 0.035f * static_cast<float>(i) * m.rng.R(0.7f, 1.3f); Hiss(m, t, 0.12f, m.rng.R(300.f, 900.f), 220.f, 0.9f, 0.8f, 0, 0.03f); Modes(m, t, m.rng.R(180.f, 420.f), kStone, 0.35f, 0.6f); } Modes(m, 0.42f, 150.f, kStone, 1.f, 1.1f); });
	One("thread", 0.9f, 0.7f, [](Mix1& m, int) { Pluck(m, 0.f, 196.f, 0.9f, 0.5f, 0.4f); Pluck(m, 0.07f, 294.f, 0.7f, 0.5f, 0.5f); Hiss(m, 0.02f, 0.4f, 900.f, 3200.f, 2.4f, 0.4f, 1); for (int i = 0; i < 7; ++i) { Hiss(m, 0.1f + 0.045f * static_cast<float>(i), 0.03f, m.rng.R(700.f, 1600.f), 500.f, 3.f, 0.5f, 0, 0.008f); } });
	One("dawn", 2.2f, 0.75f, [](Mix1& m, int) { const float f[4] = {523.f, 659.f, 784.f, 1047.f}; for (int i = 0; i < 4; ++i) { Modes(m, 0.07f * static_cast<float>(i), f[i], kGlass, 0.30f, 1.8f); Tone(m, 0.f, 1.6f, f[i] * 0.5f, f[i] * 0.5f, 0.16f, 0.f, 0.25f); } Hiss(m, 0.f, 1.2f, 2400.f, 6400.f, 2.f, 0.20f, 1); Room(m, 0.6f, 1.8f); });
	One("glasswall", 1.2f, 0.85f, [](Mix1& m, int) { for (int i = 0; i < 12; ++i) { Modes(m, 0.028f * static_cast<float>(i), m.rng.R(900.f, 3200.f), kGlass, 0.32f, 0.5f); } Hiss(m, 0.f, 0.4f, 2600.f, 5200.f, 1.8f, 0.7f, 1); Tone(m, 0.f, 0.5f, 140.f, 70.f, 0.8f, 0.15f); });
	One("thicket", 0.8f, 0.65f, [](Mix1& m, int) { for (int i = 0; i < 18; ++i) { Hiss(m, 0.03f * static_cast<float>(i), 0.05f, m.rng.R(800.f, 2600.f), 700.f, 2.2f, m.rng.R(0.4f, 1.f), 0, 0.012f); } Hiss(m, 0.f, 0.6f, 600.f, 1500.f, 1.1f, 0.5f, 1); });
	One("bind", 0.6f, 0.7f, [](Mix1& m, int) { Pluck(m, 0.f, 147.f, 1.f, 0.25f, 0.5f); for (int i = 0; i < 6; ++i) { Hiss(m, 0.04f * static_cast<float>(i), 0.05f, 500.f + 90.f * static_cast<float>(i), 420.f, 5.f, 0.9f, 0, 0.018f); } });
	One("unbind", 0.5f, 0.7f, [](Mix1& m, int) { Pluck(m, 0.f, 392.f, 1.f, 0.2f, 0.9f); Hiss(m, 0.f, 0.05f, 2600.f, 1200.f, 1.2f, 1.f, 0, 0.012f); Tone(m, 0.02f, 0.2f, 240.f, 130.f, 0.4f, 0.06f); });
	One("freeze", 1.3f, 0.8f, [](Mix1& m, int) { Hiss(m, 0.f, 0.9f, 1200.f, 5800.f, 2.4f, 0.8f, 1); for (int i = 0; i < 14; ++i) { Modes(m, 0.05f * static_cast<float>(i), 700.f + 210.f * static_cast<float>(i), kGlass, 0.22f, 0.45f); } });
	One("ice_crack", 0.7f, 0.9f, [](Mix1& m, int) { Hiss(m, 0.f, 0.05f, 4200.f, 1800.f, 0.9f, 1.4f, 0, 0.010f); Tone(m, 0.f, 0.5f, 900.f, 210.f, 0.5f, 0.10f); for (int i = 0; i < 8; ++i) { Hiss(m, 0.03f + 0.05f * static_cast<float>(i) * m.rng.R(0.6f, 1.4f), 0.03f, m.rng.R(2400.f, 6000.f), 1600.f, 1.6f, 0.7f, 0, 0.006f); } });
	One("ice_gone", 1.1f, 0.8f, [](Mix1& m, int) { Tone(m, 0.f, 0.5f, 130.f, 58.f, 1.f, 0.12f); Hiss(m, 0.f, 0.8f, 900.f, 380.f, 0.8f, 0.9f, 0, 0.18f); for (int i = 0; i < 8; ++i) { const float f = m.rng.R(300.f, 800.f); Tone(m, 0.2f + 0.08f * static_cast<float>(i), 0.08f, f, f * 1.8f, 0.24f, 0.03f); } });
	One("kindle", 1.3f, 0.8f, [](Mix1& m, int) { Hiss(m, 0.f, 0.45f, 220.f, 1100.f, 0.8f, 1.f, 1); Hiss(m, 0.2f, 1.f, 700.f, 420.f, 0.8f, 0.5f, 0, 0.3f); for (int i = 0; i < 12; ++i) { Hiss(m, 0.2f + 0.08f * static_cast<float>(i) * m.rng.R(0.8f, 1.2f), 0.03f, m.rng.R(1400.f, 3800.f), 900.f, 1.6f, 0.7f, 0, 0.007f); } });
	One("switch", 1.2f, 0.8f, [](Mix1& m, int) { Modes(m, 0.f, 311.f, kBronze, 0.8f, 0.8f); Modes(m, 0.12f, 415.f, kBronze, 0.6f, 0.7f); Hiss(m, 0.f, 0.06f, 5200.f, 2200.f, 1.f, 0.8f, 0, 0.012f); Tone(m, 0.05f, 0.8f, 118.f, 124.f, 0.35f, 0.25f); });
	One("grind", 2.4f, 0.85f, [](Mix1& m, int) { for (int i = 0; i < 22; ++i) { Hiss(m, 0.09f * static_cast<float>(i), 0.16f, 260.f * m.rng.R(0.8f, 1.3f), 210.f, 1.6f, 0.9f, 1); } Tone(m, 0.f, 2.0f, 46.f, 52.f, 0.7f, 0.f, 0.15f, 0.03f, 9.f); Modes(m, 2.02f, 130.f, kStone, 1.1f, 0.9f); });
	One("sails", 1.9f, 0.75f, [](Mix1& m, int) { for (int i = 0; i < 3; ++i) { Hiss(m, 0.45f * static_cast<float>(i), 0.6f, 240.f, 720.f, 1.f, 0.9f, 1); } for (int i = 0; i < 7; ++i) { Hiss(m, 0.2f * static_cast<float>(i), 0.12f, 420.f + 40.f * static_cast<float>(i % 3), 360.f, 9.f, 0.9f, 1); } });
	One("afloat", 1.8f, 0.8f, [](Mix1& m, int) { Hiss(m, 0.f, 1.1f, 500.f, 1200.f, 0.8f, 0.9f, 1); Modes(m, 0.55f, 98.f, kWood, 1.f, 1.2f); Tone(m, 0.5f, 0.6f, 84.f, 58.f, 0.8f, 0.2f); for (int i = 0; i < 9; ++i) { const float f = m.rng.R(260.f, 620.f); Tone(m, 0.7f + 0.1f * static_cast<float>(i), 0.09f, f, f * 1.6f, 0.24f, 0.035f); } });
	One("crumble", 1.7f, 0.95f, [](Mix1& m, int) { Hiss(m, 0.f, 0.08f, 2200.f, 700.f, 0.8f, 1.3f, 0, 0.02f); Tone(m, 0.f, 0.7f, 88.f, 40.f, 1.2f, 0.18f); for (int i = 0; i < 16; ++i) { const float t = 0.08f + 0.075f * static_cast<float>(i) * m.rng.R(0.7f, 1.3f); Modes(m, t, m.rng.R(220.f, 900.f), kStone, 0.55f * (1.f - 0.05f * static_cast<float>(i)), 0.4f); } });
	One("rootfall", 1.2f, 0.8f, [](Mix1& m, int) { for (int i = 0; i < 10; ++i) { Hiss(m, 0.05f * static_cast<float>(i), 0.07f, 340.f + 30.f * static_cast<float>(i), 300.f, 6.f, 0.9f, 0, 0.025f); } Modes(m, 0.55f, 110.f, kWood, 1.f, 1.f); Hiss(m, 0.55f, 0.4f, 1200.f, 500.f, 0.9f, 0.6f, 0, 0.08f); });
	One("lens", 1.8f, 0.7f, [](Mix1& m, int) { Modes(m, 0.f, 880.f, kGlass, 0.5f, 1.6f); Modes(m, 0.10f, 1319.f, kGlass, 0.45f, 1.6f); Tone(m, 0.f, 1.3f, 440.f, 440.f, 0.3f, 0.f, 0.3f); Room(m, 0.5f, 1.6f); });
	One("plate", 1.0f, 0.85f, [](Mix1& m, int) { Modes(m, 0.f, 196.f, kStone, 1.f, 0.9f); Modes(m, 0.16f, 165.f, kStone, 0.8f, 0.8f); Tone(m, 0.f, 0.5f, 70.f, 44.f, 0.9f, 0.12f); });
	One("fades", 0.9f, 0.5f, [](Mix1& m, int) { Hiss(m, 0.f, 0.7f, 2400.f, 500.f, 0.9f, 0.7f, 0, 0.2f); Tone(m, 0.f, 0.5f, 330.f, 220.f, 0.35f, 0.15f); });
	// The other mounts: what they walk on, how they breathe, and what each says when it comes.
	for (int take = 0; take < kTakes; ++take)
	{
		const std::string t(1, static_cast<char>('a' + take));
		One("hoof_wood_" + t, 0.42f, 0.66f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Modes(m, 0.f, 186.f * j, kWood, 1.1f, 2.2f); Tone(m, 0.f, 0.3f, 92.f * j, 78.f, 0.8f, 0.07f); Modes(m, 0.f, 940.f * j, kWood, 0.35f, 0.5f); });
		One("hoof_sand_" + t, 0.34f, 0.52f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Hiss(m, 0.f, 0.26f, 1700.f * j, 700.f, 0.8f, 0.9f, 1); Tone(m, 0.f, 0.18f, 84.f * j, 44.f, 0.7f, 0.04f); });
		One("hoof_snow_" + t, 0.36f, 0.50f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); for (int i = 0; i < 6; ++i) { Hiss(m, 0.018f * static_cast<float>(i), 0.07f, m.rng.R(1500.f, 3400.f) * j, 1100.f, 1.8f, 0.7f, 0, 0.016f); } Tone(m, 0.f, 0.16f, 92.f * j, 50.f, 0.6f, 0.04f); });
		One("hoof_mud_" + t, 0.46f, 0.60f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Tone(m, 0.f, 0.2f, 98.f * j, 40.f, 0.9f, 0.05f); Hiss(m, 0.f, 0.2f, 520.f * j, 260.f, 1.2f, 1.f, 0, 0.05f); Tone(m, 0.20f, 0.10f, 210.f * j, 520.f, 0.32f, 0.f, 0.02f); Hiss(m, 0.20f, 0.14f, 700.f, 1500.f, 2.2f, 0.5f, 1); });
		One("paw_" + t, 0.24f, 0.40f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Tone(m, 0.f, 0.16f, 128.f * j, 66.f, 0.9f, 0.028f); Hiss(m, 0.f, 0.10f, 720.f * j, 380.f, 1.f, 0.5f, 0, 0.02f); });
		One("paw_hard_" + t, 0.24f, 0.42f, [](Mix1& m, int) { const float j = m.rng.R(0.86f, 1.16f); Tone(m, 0.f, 0.14f, 140.f * j, 74.f, 0.9f, 0.024f); for (int i = 0; i < 3; ++i) { Modes(m, 0.012f + 0.011f * static_cast<float>(i), m.rng.R(2100.f, 3300.f), kWood, 0.22f, 0.4f); } });
	}
	One("breath", 0.7f, 0.5f, [](Mix1& m, int) { Hiss(m, 0.f, 0.34f, 640.f, 1500.f, 1.2f, 1.f, 1); Hiss(m, 0.30f, 0.34f, 1300.f, 520.f, 1.1f, 0.6f, 1); });
	One("pant", 0.6f, 0.45f, [](Mix1& m, int) { Hiss(m, 0.f, 0.20f, 1500.f, 2600.f, 1.6f, 1.f, 1); Hiss(m, 0.22f, 0.22f, 2100.f, 1100.f, 1.5f, 0.8f, 1); });
	One("call_sable", 1.5f, 0.72f, [](Mix1& m, int) { Cry(m, 0.f, 1.15f, {470.f, 1020.f, 940.f, 760.f, 430.f}, 1.f, 980.f, 2300.f, 0.25f, 11.f, 0.55f); Hiss(m, 1.05f, 0.3f, 800.f, 460.f, 1.4f, 0.5f, 1); Room(m, 0.25f, 0.9f); });
	One("call_bracken", 2.1f, 0.8f, [](Mix1& m, int) { Cry(m, 0.f, 1.1f, {92.f, 148.f, 142.f, 104.f}, 1.1f, 430.f, 980.f, 0.8f); Cry(m, 1.12f, 0.5f, {118.f, 150.f, 96.f}, 0.9f, 460.f, 1050.f, 0.9f); Room(m, 0.4f, 1.4f); });
	One("call_rill", 3.0f, 0.72f, [](Mix1& m, int) { Cry(m, 0.f, 2.5f, {300.f, 560.f, 590.f, 584.f, 560.f, 380.f}, 0.6f, 560.f, 1150.f, 0.05f); Tone(m, 0.35f, 1.6f, 588.f, 566.f, 0.5f, 0.f, 0.25f, 0.006f, 4.4f); Room(m, 0.6f, 2.2f); });
	One("call_flint", 1.4f, 0.7f, [](Mix1& m, int) { for (int i = 0; i < 9; ++i) { Cry(m, 0.085f * static_cast<float>(i), 0.10f, {250.f - 9.f * static_cast<float>(i), 205.f}, 1.f, 520.f, 1300.f, 0.4f); } Hiss(m, 0.8f, 0.4f, 700.f, 420.f, 1.4f, 0.7f, 1); });
	One("call_slate", 1.2f, 0.75f, [](Mix1& m, int) { Cry(m, 0.f, 0.95f, {205.f, 236.f, 228.f, 190.f}, 1.f, 760.f, 1750.f, 0.45f, 9.f, 0.6f); });
	One("call_veil", 1.3f, 0.6f, [](Mix1& m, int) { Cry(m, 0.f, 0.38f, {520.f, 700.f, 430.f}, 0.9f, 1000.f, 2500.f, 0.55f); Cry(m, 0.46f, 0.6f, {460.f, 610.f, 340.f}, 0.8f, 900.f, 2200.f, 0.75f); Room(m, 0.2f, 0.8f); });
	One("chuff", 0.6f, 0.45f, [](Mix1& m, int) { for (int i = 0; i < 4; ++i) { Hiss(m, 0.10f * static_cast<float>(i), 0.09f, 520.f, 340.f, 1.8f, 1.f - 0.18f * static_cast<float>(i), 1); } Tone(m, 0.f, 0.4f, 92.f, 74.f, 0.5f, 0.2f); });
	return v;
}
const std::vector<Item>& Items() { static const std::vector<Item> v = [] { std::vector<Item> o = MakeItems(); MoreTakes(o); return o; }(); return v; }
Heard H(std::string_view id, float volume = 1.f, float pitch = 1.f, bool flat = false) { return {FindSound(id), volume, pitch, flat}; }
} // namespace

const std::vector<SoundDef>& Sounds() { static const std::vector<SoundDef> v = [] { std::vector<SoundDef> o; for (const Item& i : Items()) { o.push_back(i.def); } return o; }(); return v; }
int FindSound(std::string_view id) { const std::vector<SoundDef>& v = Sounds(); for (size_t i = 0; i < v.size(); ++i) { if (v[i].id == id) { return static_cast<int>(i); } } return -1; }
std::vector<float> RenderSound(int index, int rate)
{
	if (index < 0 || index >= static_cast<int>(Items().size())) { return {}; }
	const Item& it = Items()[static_cast<size_t>(index)];
	Mix1 m(it.seconds, rate, it.def.loop, static_cast<uint32_t>(index) * 7919u + 3u);
	it.make(m, it.arg);
	return Finish(m, it.peak);
}
std::string Notation(int index)
{
	if (index < 0 || index >= static_cast<int>(Items().size())) { return {}; }
	const Item& it = Items()[static_cast<size_t>(index)];
	std::string o;
	Mix1 m(it.seconds, 1000, it.def.loop, static_cast<uint32_t>(index) * 7919u + 3u);
	m.sheet = &o; it.make(m, it.arg);
	char head[64]; std::snprintf(head, sizeof head, "%.5f %d\n", static_cast<double>(it.seconds), it.def.loop ? 1 : 0);
	return head + o;
}
std::string WavBytes(const std::vector<float>& samples, int rate)
{
	std::string o; const uint32_t bytes = static_cast<uint32_t>(samples.size() * 2);
	const auto U32 = [&o](uint32_t v) { for (int i = 0; i < 4; ++i) { o.push_back(static_cast<char>((v >> (8 * i)) & 255u)); } };
	const auto U16 = [&o](uint32_t v) { for (int i = 0; i < 2; ++i) { o.push_back(static_cast<char>((v >> (8 * i)) & 255u)); } };
	o += "RIFF"; U32(36 + bytes); o += "WAVEfmt "; U32(16); U16(1); U16(1); U32(static_cast<uint32_t>(rate)); U32(static_cast<uint32_t>(rate) * 2u); U16(2); U16(16); o += "data"; U32(bytes);
	for (const float s : samples) { U16(static_cast<uint32_t>(static_cast<int32_t>(Clamp(s, -1.f, 1.f) * 32767.f)) & 0xFFFFu); }
	return o;
}

namespace
{
/** One layer of a blow. What is hit rings out fuller under a heavy one. */
Heard Struck(const SoundLayer& t, int flags)
{
	if (!t.sound || !t.sound[0]) { return {}; }
	std::string id = t.sound;
	const float light = (flags & 4) ? 1.06f : 1.f;
	if ((flags & 1) && id.rfind("hit_", 0) == 0 && FindSound("finish_" + id.substr(4)) >= 0) { id = "finish_" + id.substr(4); }
	return H(id, std::min(1.f, t.volume * ((flags & 1) ? 1.1f : 1.f)), t.pitch * light);
}
} // namespace
int Layers(const Event& e, const Duel& d, Heard (&out)[3])
{
	int n = 0;
	const Weapon w = d.hero.Current();
	const auto Add = [&](const Heard& h) { if (h.sound >= 0 && n < 3) { out[n++] = h; } };
	Add(Hear(e, d));
	// A bow, a sling and a throw sound as they leave. A gun does it with its report, and there the weapon is only named for his own.
	if (e.type == Ev::Loose || (e.type == Ev::Report && e.a >= 0)) { if (n > 0) { Add(Struck(SheetOf(static_cast<Weapon>(std::clamp(e.a, 0, kWeapons - 1))).accent.release, 0)); } return n; }
	if (n == 0 || e.type != Ev::Hit || (e.b & 2) || static_cast<int>(w) <= kBosses) { return n; }
	for (int i = 1; i < 3; ++i) { Add(Struck(SheetOf(w).accent.impact[i], e.b)); }
	return n;
}
static uint32_t Roll() { static uint32_t dice = 0x9e3779b9u; dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return dice; }
/** For every sound the takes it can be played in, itself first. Most have only themselves. */
static const std::vector<std::vector<int>>& AllTakes()
{
	static const std::vector<std::vector<int>> all = []
	{
		std::map<std::string, int> at;
		const std::vector<SoundDef>& v = Sounds();
		for (size_t i = 0; i < v.size(); ++i) { at[v[i].id] = static_cast<int>(i); }
		std::vector<std::vector<int>> o(v.size());
		for (size_t i = 0; i < v.size(); ++i)
		{
			o[i].push_back(static_cast<int>(i));
			for (char c = 'b'; c <= 'l'; ++c) { const auto next = at.find(v[i].id + "_" + c); if (next == at.end()) { break; } o[i].push_back(next->second); }
		}
		return o;
	}();
	return all;
}
Heard Vary(const Heard& h)
{
	const std::vector<std::vector<int>>& all = AllTakes();
	if (h.sound < 0 || h.sound >= static_cast<int>(all.size())) { return h; }
	const std::vector<int>& takes = all[static_cast<size_t>(h.sound)];
	const size_t n = takes.size();
	if (n < 2) { return h; }
	// When each take was last heard. The newest few of them, half of all but never more than four, wait their turn.
	static std::vector<uint32_t> heard(all.size(), 0u); static uint32_t now = 0;
	const size_t rest = std::min<size_t>(n / 2, 4);
	size_t take = Roll() % n;
	for (size_t tries = 0; tries < n; ++tries, take = (take + 1) % n)
	{
		const uint32_t mine = heard[static_cast<size_t>(takes[take])];
		size_t newer = 0; for (const int t : takes) { newer += heard[static_cast<size_t>(t)] > mine; }
		if (mine == 0 || newer >= rest) { break; }
	}
	heard[static_cast<size_t>(takes[take])] = ++now;
	Heard o = h;
	o.sound = takes[take];
	o.pitch *= 0.97f + 0.06f * static_cast<float>(Roll() % 1000u) * 0.001f;
	o.volume *= 0.92f + 0.12f * static_cast<float>(Roll() % 1000u) * 0.001f;
	return o;
}
/** Any take but the last four, a little higher or lower, a little louder or softer: feet have no pattern. */
static Heard OneTake(const std::string& what, float volume, float pitch)
{
	static int last[4] = {-1, -1, -1, -1}; static int turn = 0;
	int take = static_cast<int>(Roll() % static_cast<uint32_t>(kTakes));
	while (take == last[0] || take == last[1] || take == last[2] || take == last[3]) { take = (take + 1) % kTakes; }
	last[turn++ % 4] = take;
	const float high = static_cast<float>(Roll() % 1000u) * 0.001f, loud = static_cast<float>(Roll() % 1000u) * 0.001f;
	return H(what + static_cast<char>('a' + static_cast<char>(take)), volume * (0.84f + 0.30f * loud), pitch * (0.96f + 0.08f * high));
}
static Heard OneStep(const char* floor, float volume, float pitch) { return OneTake(std::string("step_") + floor + "_", volume, pitch); }
Heard Hear(const Event& e, const Duel& d)
{
	const Weapon w = d.hero.Current();
	const WeaponDef& def = GetWeapon(w);
	const float size = def.hands == 2 ? 0.84f : (def.hands == 3 ? 1.18f : 1.f);
	{ Heard own; own.sound = ReedHeard(e, own.volume, own.pitch); if (own.sound >= 0) { return own; } }
	switch (e.type)
	{
	case Ev::Swing: return e.b ? H("swing_heavy", 0.8f, size) : H("swing_light", 0.7f, size);
	case Ev::Hit: if (e.b & 2) { return H("echo_hit", 0.9f); } if (static_cast<int>(w) > kBosses) { return Struck(SheetOf(w).accent.impact[0], e.b); } return H(std::string(e.b & 1 ? "finish_" : "hit_") + def.sound, (e.b & 1) ? 1.f : 0.9f, (e.b & 4) ? 1.06f : 1.f);
	case Ev::HeroHit: return H("hurt", Clamp(0.5f + e.v * 0.02f, 0.5f, 1.f), 1.f, true);
	case Ev::Block: return e.b == 3 ? H("block", 0.35f, 1.4f) : H("block", e.b ? 0.6f : 0.9f, e.b ? 1.15f : 1.f);
	case Ev::Parry: return H("parry", 1.f, 1.f, true);
	case Ev::GuardBreak: return H("guard_break");
	case Ev::Dodged: return e.b == 2 ? Heard() : H("dodged", 0.8f, 1.f, true);
	case Ev::PerfectDodge: return H("dodge_perfect", 1.f, 1.f, true);
	case Ev::Glint: return H("glint", e.b ? 0.55f : 0.5f, e.b ? 0.72f : 1.f, true);
	case Ev::Tumble: return H("dodge_roll", 0.8f, 1.f - 0.09f * static_cast<float>(e.b), true);
	case Ev::Answer: return H("expose", 0.9f, 1.5f, true);
	case Ev::Riposte: return H("riposte", 1.f, 1.f, true);
	case Ev::Kill: return H("kill", 0.8f);
	case Ev::BossDown: return H("boss_down", 1.f, 1.f, true);
	case Ev::BossPhase: return H("phase", 1.f, 1.f, true);
	case Ev::Telegraph: { if (e.tag == std::string_view("toll")) { return H("toll", 1.f, 1.f, true); } const int cue = std::clamp(e.b, 0, static_cast<int>(Cue::Stomp)); const Fighter* f = d.Find(e.a); return cue ? H(std::string("cue_") + kCues[cue], 0.85f, f && f->IsBoss() ? 0.86f : 1.08f) : Heard{}; }
	case Ev::Unblockable: return H("unblockable", 1.f, 1.f, true);
	case Ev::EchoSpawn: return H("echo", 0.6f);
	case Ev::EchoHit: return H("echo_hit", 0.8f);
	case Ev::PincerStart: return H("pincer", 0.9f, 1.f, true);
	case Ev::PincerBlocked: return H("deny", 0.8f, 0.8f, true);
	case Ev::AwakenStart: return H("awaken", 1.f, def.hands == 2 ? 0.89f : (def.hands == 3 ? 1.12f : 1.f), true);
	case Ev::AwakenEnd: return H("awaken_end", 0.9f, 1.f, true);
	case Ev::Swap: return H("swap", 0.8f, size, true);
	case Ev::HealStart: return H("cue_fan", 0.4f, 1.2f, true);
	case Ev::HealDone: return H("heal", 0.9f, 1.f, true);
	case Ev::Art: return H("art", 0.85f);
	case Ev::Mark: return e.tag == std::string_view("page") ? H("hit_paper", 0.8f, 1.1f) : H("mark", 0.7f);
	case Ev::Reveal: return H("reveal", 0.8f);
	case Ev::PropHit: if (e.tag == std::string_view("place")) { return {e.a, e.v, 1.f, false}; } if (e.tag == std::string_view("lift")) { return H("winch", 0.8f); } if (e.tag == std::string_view("gust")) { return H("gust", 0.9f * e.v, 1.f, true); } if (e.tag == std::string_view("song")) { return H("song", 0.7f); } if (e.tag == std::string_view("bolt")) { return H("bolt", 0.9f); } return H("hit_stone", 0.8f);
	case Ev::PropBroken: return H("break");
	case Ev::Expose: return H("expose", 1.f, 1.f, true);
	case Ev::Floor: return H("ground");
	case Ev::Eruption: return e.tag == std::string_view("growth") ? H("finish_sap", 0.85f) : e.tag == std::string_view("windfall") ? H("finish_sap", 0.85f, 0.82f) : H("ground");
	case Ev::Footstep: return e.tag == std::string_view("armor") ? H("swap", 0.35f, 0.62f) : e.tag == std::string_view("boots") ? OneStep("stone", 0.7f, 0.94f) : OneStep("tile", 1.f, 1.1f);
	case Ev::CopyBurst: return H("hit_glass", 0.9f, 0.8f);
	case Ev::HymnBreak: return H("finish_glass", 0.9f, 0.7f);
	case Ev::HymnFail: return H("cue_chant", 0.8f, 0.7f);
	case Ev::Wave: return H("wave", 0.8f);
	case Ev::Volley: return H("volley", 0.9f);
	case Ev::Chain: return H("swing_heavy", 0.7f, 1.3f);
	case Ev::DecoySwap: return H("rewind", 0.7f, 1.4f, true);
	case Ev::Rewind: return H("rewind", 0.9f, 1.f, true);
	case Ev::Deflect: return H("parry", 0.6f, 1.25f);
	case Ev::LastCrossing: return H("shrine", 1.f, 0.7f, true);
	case Ev::HeroDown: return H("down", 1.f, 1.f, true);
	case Ev::FightStart: return H("toll", 0.8f, 0.8f, true);
	case Ev::MasteryKill: return H("bell", 0.6f, 1.2f, true);
	case Ev::EliteCounter: return H("expose", 0.8f, 1.3f, true);
	case Ev::Trial: return H("mark", 0.7f, 1.2f, true);
	case Ev::Fear: return H("fear", 0.9f, 1.f, true);
	case Ev::Deny: return H("deny", 0.7f, 1.f, true);
	case Ev::Cast:
	{
		static constexpr std::string_view cast[kElements] = {"thunder", "fire", "frost", "gale", "flood", "heave", "thread", "dawn"};
		const int el = std::clamp(e.a, 0, kElements - 1);
		return H(cast[el], el == 1 || el == 5 ? 0.95f : 0.9f, 1.f, true);
	}
	case Ev::Raise: return e.b == 2 ? H("thicket", 0.8f) : e.b == 1 ? H("glasswall", 0.9f) : H("heave", 0.9f, 1.15f);
	case Ev::Bound: return e.a >= 0 ? H("bind", 0.8f, e.b ? 0.8f : 1.f) : Heard{};
	case Ev::Snap: return e.b == 1 ? H("kindle", 0.6f, 1.2f) : H("unbind", e.b == 0 ? 0.45f : 0.8f);
	case Ev::Thaw: return e.b == 0 ? H("ice_crack", 0.8f) : e.b == 1 ? H("ice_gone", 0.8f) : H("freeze", 0.45f);
	case Ev::Worked:
	{
		if (e.b == 2) { return H("grind", 0.9f); }
		if (e.b == 3) { return H("fades", 0.7f); }
		if (e.tag == std::string_view("out")) { return H("fades", 1.f, 0.8f); }
		static constexpr std::string_view work[kMarkKinds] = {"kindle", "kindle", "switch", "freeze", "sails", "afloat", "plate", "crumble", "rootfall", "lens"};
		return H(work[std::clamp(e.a, 0, kMarkKinds - 1)], 0.95f);
	}
	case Ev::Bolt: return e.a > 0 ? H("arc", 0.8f) : Heard{};
	case Ev::Burst: return H("react", 0.95f);
	case Ev::Burn: return H("arc", 0.25f, 0.6f);
	case Ev::Doubt: return H("doubt", 0.7f);
	case Ev::Spotted: return H("spotted", 0.8f);
	case Ev::Lost: return H("lost", 0.7f);
	case Ev::Found: return H("found", 0.8f);
	case Ev::Slay: return H("takedown", 0.7f, e.tag == std::string_view("knock") ? 0.85f : 1.f);
	case Ev::Toss: return H("toss", 0.6f);
	case Ev::Clack: return e.tag == std::string_view("coin") ? H("hit_coin", 0.7f, e.b ? 1.25f : 1.f) : H("clack", 0.9f);
	case Ev::Alarm: return H("alarm", 1.f);
	case Ev::Reach:
		switch (static_cast<ReachCue>(e.a))
		{
		case ReachCue::Lined: return H("ready", 0.35f, 1.3f, true);
		case ReachCue::Buckle: return H("bolt_seat", 0.9f, 1.15f);
		case ReachCue::Call: return H("gather", 0.7f, 0.8f);
		case ReachCue::Bell: return H("toll", 0.9f, 1.25f);
		case ReachCue::Tie: return H("unbind", 0.9f);
		case ReachCue::Step: return H("dodged", 0.6f, 1.2f, true);
		case ReachCue::Dive: return H("expose", 0.8f, 1.2f);
		case ReachCue::Bank: return H("parry", 0.8f, 0.9f);
		case ReachCue::Lane: return H("stick", 0.8f, 1.5f);
		case ReachCue::Latch: return H("latch", 1.f);
		case ReachCue::Crash: return H("break");
		default: return {};
		}
	case Ev::Omen:
	{
		// The host hears it a few steps away. How far it really is, is in the voice, and so is a wall between.
		const float wall = e.b ? 0.55f : 1.f, near = Clamp(1.12f - e.v / 260.f, 0.35f, 1.f) * wall;
		switch (static_cast<Omen>(e.a))
		{
		case Omen::Hooves: return H("gallop", near); case Omen::Birds: return H("birds", 0.4f * wall + 0.6f * near); case Omen::Bell: return H("harness", 0.9f * near); case Omen::Howl: return H("howl", near);
		case Omen::Voices: return H("humming", near); case Omen::Horn: return H("horn", near); case Omen::Gun: return H("musket", near, 0.8f); default: return {};
		}
	}
	case Ev::Thunder: return e.a > 0 ? H("storm", Clamp(1.15f - e.v / 2600.f, 0.45f, 1.f), Clamp(1.12f - e.v / 6000.f, 0.8f, 1.1f), true) : Heard{};
	case Ev::Bang: return H("musket", 1.f);
	case Ev::Nock:
		switch (static_cast<Style>(e.b)) { case Style::Shortbow: return H("string_pull", 0.6f, 1.3f); case Style::Bow: return H("string_pull", 0.7f, 1.05f); case Style::Longbow: return H("string_pull", 0.8f, 0.82f); case Style::Greatbow: return H("string_pull", 0.9f, 0.66f); case Style::Sling: return H("whirl", 0.8f); default: return H("toss", 0.3f, 1.4f); }
	case Ev::Loose:
		switch (static_cast<Style>(e.b))
		{
		case Style::Shortbow: return H("string_loose", 0.7f, 1.15f);
		case Style::Bow: return H("string_loose", 0.8f, 0.95f);
		case Style::Longbow: return H("string_deep", 0.85f, 1.1f);
		case Style::Greatbow: return H("string_deep", 1.f, 0.84f);
		case Style::Crossbow: return H("latch", 0.9f);
		case Style::Musket: return {}; // the report says it all
		case Style::Sling: return H("toss", 0.8f, 0.8f);
		case Style::Tube: return H("blow", 0.8f);
		case Style::Chakram: return H("swing_light", 0.8f, 0.8f);
		default: return H("toss", 0.8f, 1.2f);
		}
	case Ev::Report: return H("report", 1.f, e.a < 0 ? 1.f : e.a == static_cast<int>(Weapon::RoadCarbine) ? 1.14f : e.a == static_cast<int>(Weapon::RainBell) ? 0.94f : 0.88f);
	case Ev::Stick: return e.b == 3 ? H("clatter", 0.6f) : e.b == 2 ? H("stick", 0.6f, 1.5f) : H("stick", e.b ? 0.5f : 0.8f, e.b ? 0.8f : 1.f);
	case Ev::Load:
	{
		if (e.b == 9) { return H("ready", 0.8f); }
		const RangedDef* r = e.a >= 0 && e.a < kWeapons ? &GetRanged(static_cast<Weapon>(e.a)) : nullptr;
		if (r && r->style == Style::Crossbow) { return e.b == 0 ? H("winding", 0.8f) : H("bolt_seat", 0.8f); }
		if (r && r->style != Style::Musket) { return H("gather", 0.6f); }
		const char* const parts[] = {"powder", "ball", "ram", "powder"};
		return H(parts[std::clamp(e.b, 0, 3)], 0.8f, e.b == 3 ? 1.4f : 1.f);
	}
	case Ev::Sign:
	{
		const Accent& a = SheetOf(static_cast<Weapon>(std::clamp(e.a, 0, kWeapons - 1))).accent;
		switch (static_cast<Beat>(e.b))
		{
		case Beat::Ready: return H(a.ready.sound, a.ready.volume, a.ready.pitch, true);
		case Beat::Off: return H(a.off.sound, a.off.volume, a.off.pitch);
		case Beat::Faded: return H("mark", 0.22f, 0.7f, true);
		case Beat::Crossed: return H("ready", 0.4f, 1.2f);
		default: return e.tag[0] ? H(std::string(e.tag), 0.8f, e.v > 0.f ? e.v : 1.f) : H("ready", 0.3f, 1.3f);
		}
	}
	case Ev::Dry: return e.b == 0 ? H("dry", 0.9f) : H("dry", 0.5f, 0.7f);
	case Ev::Pick: return H("gather", 0.7f, e.a == static_cast<int>(Ammo::None) ? 1.3f : 1.f);
	case Ev::Infuse: return e.a < 0 ? H("bell", 0.35f, e.b ? 1.5f : 1.1f) : H("mark", 0.6f, 0.9f + 0.12f * static_cast<float>(e.a));
	default: return {};
	}
}
Heard Hoofbeat(Mount who, Stuff on, float speed, float force)
{
	const bool paw = who == Mount::Rill || who == Mount::Veil;
	static const char* const hoof[] = {"hoof_", "hoof_wood_", "hoof_soft_", "hoof_snow_", "hoof_sand_", "hoof_mud_", "hoof_wet_"};
	static const char* const pad[] = {"paw_hard_", "paw_hard_", "paw_", "hoof_snow_", "hoof_sand_", "hoof_mud_", "hoof_wet_"};
	// A small foot sounds higher than a big one, and a quiet animal is quiet here too.
	static const float pitch[kMounts] = {1.f, 1.12f, 1.f, 0.86f, 1.08f, 1.06f};
	return OneTake((paw ? pad : hoof)[static_cast<int>(on)], Clamp(0.45f + speed * 0.00028f, 0.45f, 0.85f) * Clamp(0.45f + 0.55f * force, 0.3f, 1.2f) * (0.25f + 0.75f * HabitOf(who).loud), pitch[static_cast<int>(who)]);
}
/** What a mount says: when it comes, and when something is not to its liking. */
static Heard Voice(float v, bool cross)
{
	const Mount m = static_cast<Mount>(std::clamp(static_cast<int>(v), 0, kMounts - 1));
	const bool paw = m == Mount::Rill || m == Mount::Veil;
	return cross ? H(paw ? "chuff" : "snort", 0.7f, m == Mount::Slate ? 1.2f : m == Mount::Veil ? 1.1f : 1.f) : H(std::string("call_") + GetMount(m).id, 0.85f);
}
Heard Hear(const StepEvent& e)
{
	switch (e.type)
	{
	case Step::Jump: return H("jump", 0.8f); case Step::Land: return H("land", Clamp(0.35f + e.v * 0.0006f, 0.35f, 0.9f)); case Step::HardLand: return H("land_hard"); case Step::Roll: return H("roll"); case Step::PerfectRoll: return H("roll_perfect");
	case Step::Vault: return H("vault"); case Step::Grab: return H("grab"); case Step::PullUp: return H("vault", 0.7f, 0.85f); case Step::Drop: return H("jump", 0.5f, 0.8f); case Step::WallKick: return H("kick"); case Step::WallRun: return H("kick", 0.7f, 1.15f);
	case Step::Dash: return H("dash"); case Step::Cloud: return H("cloud"); case Step::Hook: return H("hook"); case Step::Swing: return H("swing_heavy", 0.6f, 0.9f); case Step::Slide: return H("slide"); case Step::Splash: return e.v < 1.f ? H("splash", 0.4f, 1.25f) : H("splash"); case Step::GripLow: return H("grip_low"); case Step::Slip: return H("slip");
	case Step::Call: return H("whistle", 0.9f, 1.f, true); case Step::Mount: return H("mount", 0.8f); case Step::Dismount: return H("mount", 0.6f, 0.9f); case Step::Rear: return Voice(e.v, false); case Step::Shy: return Voice(e.v, true); case Step::Balk: return H("snort", 0.7f, 0.95f);
	case Step::Breath:
	{
		// The whole part says who breathes, the rest how hard.
		const int who = std::clamp(static_cast<int>(e.v), 0, kMounts - 1);
		const bool paw = who == static_cast<int>(Mount::Rill) || who == static_cast<int>(Mount::Veil);
		return H(paw ? "pant" : "breath", 0.12f + 0.55f * (e.v - static_cast<float>(who)), paw ? 1.f : 0.92f);
	}
	case Step::Hoof: return Hoofbeat(Mount::Sable, Stuff::Stone, 900.f);
	default: return {};
	}
}
Heard Footfall(Region r, uint32_t tags, float speed, bool wet, Stuff on, float level)
{
	// What the land is made of, for everybody whose floor nobody has looked at.
	static const char* const land[] = {"wet", "leaf", "wood", "ash", "snow", "stone", "mud", "sand", "grit", "root", "salt", "silt"};
	static const char* const soft[] = {"grass", "leaf", "sand", "ash", "snow", "grass", "mud", "sand", "grit", "root", "salt", "silt"};
	const int at = std::clamp(static_cast<int>(r), 0, static_cast<int>(sizeof(land) / sizeof(land[0])) - 1);
	const char* f = land[at];
	switch (on)
	{
	// Rain lies on the stones of the capital and the harbour. A sloping stone floor is a roof, and roofs are tiled.
	case Stuff::Stone: f = level < 0.97f ? "tile" : r == Region::Crownreach || r == Region::DrownedHarbor ? "wet" : r == Region::BasaltMarch ? "grit" : "stone"; break;
	case Stuff::Wood: f = "wood"; break;
	case Stuff::Soft: f = soft[at]; break;
	case Stuff::Snow: f = r == Region::MirrorCoast || r == Region::OchreExpanse ? "salt" : "snow"; break;
	case Stuff::Sand: f = "sand"; break;
	case Stuff::Mud: f = r == Region::StillwaterReach ? "silt" : "mud"; break;
	case Stuff::Water: f = "water"; break;
	default: break;
	}
	if (tags & ST_Beam) { f = "wood"; } if (tags & ST_Wire) { f = "wire"; } if (tags & ST_Mirror) { f = "tile"; } if (wet || (tags & ST_Water)) { f = "water"; }
	return OneStep(f, Clamp(0.24f + speed * 0.00044f, 0.24f, 0.64f), 1.f);
}
Score ScoreFor(Region r, bool title, bool bossFight, bool danger, float height)
{
	Score s; const std::string land = kLands[static_cast<int>(r) < kScored ? static_cast<int>(r) : 0];
	s.ambience = FindSound("air_" + land); s.ambienceVolume = Clamp(0.16f + height * 0.00002f, 0.16f, 0.30f);      // the air lies under the steps, not over them
	s.music = FindSound(title ? std::string("title") : (bossFight ? "boss_" : danger ? "fight_" : "walk_") + land); s.musicVolume = title ? 0.9f : (bossFight ? 0.85f : danger ? 0.7f : 0.5f);
	return s;
}
} // namespace ab
