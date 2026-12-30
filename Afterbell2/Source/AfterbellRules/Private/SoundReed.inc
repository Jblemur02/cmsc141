// Part of Sound.cpp: what the guardians of the delta, the expanse and the march sound like, and the two voices their weapons add.
// These go to the end of the list, so that every sound before them keeps its own dice.
// Dry reed: a hollow tube that rattles. Flint: two hard edges, very high and gone at once.
const std::vector<Partial> kReed = {{1.f, 0.9f, 0.030f}, {3.02f, 0.7f, 0.024f}, {5.05f, 0.45f, 0.016f}, {7.1f, 0.25f, 0.010f}};
const std::vector<Partial> kFlint = {{1.f, 0.5f, 0.018f}, {1.36f, 0.8f, 0.026f}, {2.21f, 0.7f, 0.014f}, {3.05f, 0.5f, 0.010f}};
const Family kReedVoice[] = {{"reed", 236.f, 1.f, 0.22f, 3000.f, 1.35f, &kReed}, {"flint", 1880.f, 1.3f, 0.75f, 8200.f, 0.85f, &kFlint}};

void ReedSounds(std::vector<Item>& v)
{
	const auto One = [&v](const std::string& id, float s, float peak, void (*f)(Mix1&, int), int arg = 0) { v.push_back({{id, false}, s, peak, f, arg}); };
	for (int i = 0; i < 2; ++i)
	{
		One(std::string("hit_") + kReedVoice[i].id, 0.55f, 0.92f, [](Mix1& m, int a) { Impact(m, kReedVoice[a], false); if (a == 0) { for (int k = 1; k < 5; ++k) { Modes(m, 0.018f * static_cast<float>(k), 236.f * m.rng.R(0.9f, 1.5f), kReed, 0.4f, 0.8f); } } }, i);
		One(std::string("finish_") + kReedVoice[i].id, 1.7f, 0.97f, [](Mix1& m, int a) { Impact(m, kReedVoice[a], true); if (a == 0) { for (int k = 1; k < 9; ++k) { Modes(m, 0.022f * static_cast<float>(k), 200.f * m.rng.R(0.9f, 1.7f), kReed, 0.45f, 1.1f); } } }, i);
	}
	// Two leaves on a ratchet, and the river leaning on them.
	One("gates", 3.0f, 0.92f, [](Mix1& m, int) { for (int i = 0; i < 14; ++i) { const float t = 0.10f + 0.17f * static_cast<float>(i); Modes(m, t, 260.f, kWood, 0.7f, 1.2f); Modes(m, t, 720.f, kBronze, 0.10f, 0.3f); } Hiss(m, 0.f, 2.9f, 240.f, 620.f, 0.8f, 0.9f, 1); Tone(m, 0.f, 2.6f, 58.f, 74.f, 0.6f, 0.f, 0.3f); Room(m, 0.4f, 1.4f); });
	One("surge", 2.2f, 0.95f, [](Mix1& m, int) { Tone(m, 0.f, 0.5f, 92.f, 36.f, 1.2f, 0.16f); Hiss(m, 0.f, 2.1f, 300.f, 1500.f, 0.7f, 1.2f, 1); Hiss(m, 0.7f, 1.3f, 1900.f, 700.f, 0.9f, 0.7f, 0, 0.4f); Room(m, 0.3f, 1.f); });
	// Hollow hooves, too heavy and too even to be animals.
	One("herd", 3.2f, 0.95f, [](Mix1& m, int) { for (int i = 0; i < 46; ++i) { const float t = 0.05f + 0.062f * static_cast<float>(i) + m.rng.R(0.f, 0.03f); Tone(m, t, 0.16f, m.rng.R(86.f, 116.f), 46.f, 0.7f, 0.035f); if (i % 3 == 0) { Modes(m, t, m.rng.R(300.f, 380.f), kBronze, 0.12f, 0.35f); } } Hiss(m, 0.f, 3.1f, 180.f, 340.f, 0.8f, 0.7f, 1); Room(m, 0.3f, 1.2f); });
	One("crack", 1.6f, 0.95f, [](Mix1& m, int) { for (int i = 0; i < 9; ++i) { const float t = 0.09f * static_cast<float>(i) * m.rng.R(0.7f, 1.2f); Hiss(m, t, 0.05f, m.rng.R(1800.f, 4200.f), 900.f, 1.f, 1.f, 0, 0.008f); Modes(m, t, m.rng.R(210.f, 520.f), kStone, 0.6f, 1.2f); } Tone(m, 0.f, 1.4f, 44.f, 62.f, 0.7f, 0.f, 0.3f); });
	One("rockfall", 1.9f, 0.96f, [](Mix1& m, int) { Tone(m, 0.f, 0.6f, 104.f, 32.f, 1.3f, 0.14f); for (int i = 0; i < 16; ++i) { Modes(m, 0.07f * static_cast<float>(i) * m.rng.R(0.6f, 1.3f), m.rng.R(130.f, 640.f), kStone, 0.75f - 0.035f * static_cast<float>(i), 1.7f); } Hiss(m, 0.f, 1.5f, 800.f, 220.f, 0.8f, 0.8f, 0, 0.35f); });
	One("arrowfall", 0.7f, 0.7f, [](Mix1& m, int) { for (int i = 0; i < 6; ++i) { const float t = 0.028f * static_cast<float>(i); Hiss(m, t, 0.06f, 3600.f, 1300.f, 1.6f, 0.7f, 0, 0.012f); Modes(m, t, 260.f * m.rng.R(0.85f, 1.2f), kWood, 0.5f, 1.4f); } });
	One("wake", 0.6f, 0.45f, [](Mix1& m, int) { Hiss(m, 0.f, 0.55f, 900.f, 1900.f, 1.6f, 0.9f, 1); for (int i = 0; i < 3; ++i) { Tone(m, 0.06f + 0.11f * static_cast<float>(i), 0.09f, 520.f + 130.f * static_cast<float>(i), 900.f, 0.22f, 0.03f); } });
	One("knock", 0.5f, 0.8f, [](Mix1& m, int) { Tone(m, 0.f, 0.3f, 132.f, 66.f, 1.f, 0.05f); Modes(m, 0.f, 260.f, kStone, 0.9f, 1.6f); });
	One("deepknock", 1.8f, 0.97f, [](Mix1& m, int) { Hiss(m, 0.f, 0.18f, 200.f, 900.f, 1.4f, 0.6f, 1); Tone(m, 0.12f, 1.4f, 78.f, 24.f, 1.5f, 0.34f); for (int i = 0; i < 6; ++i) { Modes(m, 0.12f + 0.04f * static_cast<float>(i), m.rng.R(150.f, 420.f), kStone, 0.6f, 1.8f); } Room(m, 0.35f, 1.2f); });
	One("owed", 0.7f, 0.55f, [](Mix1& m, int) { Modes(m, 0.f, 680.f, kString, 0.5f, 2.2f); Hiss(m, 0.f, 0.3f, 1200.f, 2600.f, 3.f, 0.4f, 1); Modes(m, 0.14f, 1020.f, kString, 0.3f, 2.f); });
	One("cage", 1.0f, 0.8f, [](Mix1& m, int) { for (int i = 0; i < 11; ++i) { Modes(m, 0.055f * static_cast<float>(i), 210.f + 26.f * static_cast<float>(i), kReed, 0.7f, 1.3f); Hiss(m, 0.055f * static_cast<float>(i), 0.05f, 2600.f, 1500.f, 2.2f, 0.5f, 0, 0.012f); } });
}

/** Events that carry one of our tags. Everything else goes the usual way. */
int ReedHeard(const Event& e, float& volume, float& pitch)
{
	const std::string_view tag = e.tag;
	const auto Say = [&](std::string_view id, float v, float p) { volume = v; pitch = p; return FindSound(id); };
	switch (e.type)
	{
	case Ev::Floor: if (tag == "The gates are closing") { return Say("gates", 1.f, 1.f); } if (tag == "The herd is out") { return Say("herd", 1.f, 1.f); } break;
	case Ev::Telegraph: if (tag == "surge") { return Say("surge", 1.f, 1.f); } if (tag == "cracks") { return Say("crack", 1.f, 1.f); } break;
	case Ev::Eruption:
		if (tag == "cracks") { return Say("rockfall", 1.f, 0.8f); }
		if (tag == "stones") { return Say("rockfall", 1.f, 1.f); }
		if (tag == "thorns") { return Say("finish_reed", 0.9f, 0.9f); }
		if (tag == "arrows") { return Say("arrowfall", 0.9f, 1.f); }
		if (tag == "earthline") { return Say("rockfall", 0.55f, 1.25f); }
		if (tag == "eknock") { return Say("deepknock", 1.f, 1.f); }
		break;
	case Ev::Footstep: if (tag == "wake") { return Say("wake", 0.8f, 1.f); } break;
	case Ev::Mark:
		if (tag == "entry") { return Say("clack", 0.7f, 0.9f + 0.12f * static_cast<float>(e.b)); }
		if (tag == "knock") { return Say("knock", 0.7f, 0.8f + 0.07f * static_cast<float>(e.b)); }
		if (tag == "debt") { return Say("owed", 0.5f, 1.f); }
		break;
	case Ev::Volley: if (tag == "debt") { return Say("volley", 1.f, 0.85f); } break;
	case Ev::Chain: if (tag == "cage") { return Say("cage", 0.9f, 1.f); } if (tag == "crook") { return Say("hook", 0.8f, 0.75f); } break;
	case Ev::PropBroken: if (tag == "basket") { return Say("finish_reed", 0.8f, 1.15f); } break;
	default: break;
	}
	return -1;
}
