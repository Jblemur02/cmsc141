// Part of Figure.cpp: how the six weapons of the delta, the expanse and the march are carried when nothing is happening.

/** True when the weapon has a way of its own. `upright` is for guardians and soldiers, who hold a pole like a flag. */
bool ReedCarry(Stance& s, Gear g, bool upright)
{
	switch (g)
	{
	case Gear::SluiceFork:
		if (upright) { s.hand[1] = {17.f, 36.f, 14.f}; s.blade = {0.02f, 0.05f, 1.f}; s.edge = {0.f, 1.f, 0.f}; }
		else { s.hand[1] = {8.f, 16.f, 12.f}; s.blade = {0.72f, -0.34f, 0.60f}; s.edge = {0.4f, 0.9f, 0.f}; s.join = 36.f; }
		return true;
	// The lash trails beside her, off the ground.
	case Gear::ReedWhip: s.hand[1] = {4.f, 30.f, -8.f}; s.blade = {-0.78f, 0.38f, -0.18f}; s.edge = {0.3f, 0.9f, 0.f}; s.hand[0] = {20.f, -20.f, 4.f}; return true;
	case Gear::LedgerBow: s.hand[0] = {26.f, -26.f, 2.f}; s.blade = {0.90f, -0.30f, -0.15f}; s.edge = {0.12f, -0.12f, 0.98f}; s.hand[1] = {18.f, 20.f, 0.f}; return true;
	// A walking stick first.
	case Gear::HerdCrook:
		if (upright) { s.hand[1] = {19.f, 37.f, 20.f}; s.blade = {0.06f, 0.05f, 1.f}; s.edge = {1.f, 0.f, 0.f}; }
		else { s.hand[1] = {24.f, 26.f, 22.f}; s.blade = {0.10f, 0.16f, 0.98f}; s.edge = {0.9f, -0.3f, 0.f}; }
		return true;
	// Under the arm, its head forward and low.
	case Gear::BasaltRam:
		if (upright) { s.hand[1] = {24.f, 24.f, -6.f}; s.blade = {0.66f, -0.52f, 0.54f}; s.edge = {0.f, 0.7f, 0.7f}; s.join = -28.f; }
		else { s.hand[1] = {14.f, 20.f, -14.f}; s.blade = {0.84f, -0.44f, -0.10f}; s.edge = {0.4f, 0.8f, 0.f}; s.join = -28.f; }
		return true;
	case Gear::HollowPicks: s.hand[1] = {23.f, 21.f, 6.f}; s.blade = {0.42f, 0.10f, 0.90f}; s.edge = {0.88f, -0.2f, -0.4f}; s.hand[0] = {17.f, -27.f, -14.f}; s.blade2 = {0.72f, -0.10f, -0.62f}; return true;
	default: return false;
	}
}
