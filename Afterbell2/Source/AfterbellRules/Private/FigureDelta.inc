// How the arms of the far shore's six are carried, and the stances their owners take. Included by Figure.cpp.

/** True when the weapon has a carry of its own. */
bool DeltaCarry(Stance& s, Gear g)
{
	switch (g)
	{
	case Gear::PruningHook: s.hand[1] = {20.f, 27.f, -12.f}; s.blade = {0.42f, 0.10f, 0.90f}; s.edge = {0.90f, 0.f, -0.42f}; s.hand[0] = {14.f, -24.f, -10.f}; return true;
	case Gear::SealBlade: s.hand[1] = {25.f, 9.f, -2.f}; s.blade = {0.02f, 0.16f, 0.98f}; s.edge = {1.f, 0.f, 0.f}; s.hand[0] = {20.f, -9.f, -9.f}; return true;
	case Gear::SunLance: s.hand[1] = {-12.f, 20.f, -10.f}; s.blade = {0.84f, -0.10f, 0.53f}; s.edge = {0.f, 0.35f, 0.93f}; s.join = 40.f; return true;
	case Gear::CoralBuckler: s.hand[1] = {32.f, 13.f, 8.f}; s.blade = {0.48f, 0.86f, 0.10f}; s.edge = {0.f, 0.f, 1.f}; s.hand[0] = {-8.f, -24.f, -4.f}; return true;
	case Gear::QuillSaber: s.hand[1] = {29.f, 15.f, 24.f}; s.blade = {0.50f, 0.42f, -0.76f}; s.edge = {0.80f, 0.f, 0.60f}; s.elbow = 0.5f; s.hand[0] = {-17.f, -9.f, -16.f}; return true;
	case Gear::BalanceScales: s.hand[1] = {29.f, 17.f, 0.f}; s.blade = {0.02f, 0.f, 1.f}; s.edge = {0.10f, 1.f, 0.f}; s.hand[0] = {12.f, -31.f, -12.f}; return true;
	case Gear::ReefPike: s.hand[1] = {12.f, 27.f, 2.f}; s.blade = {0.72f, -0.08f, 0.70f}; s.edge = {0.f, 1.f, 0.f}; return true;
	default: return false;
	}
}
/** What the left hand of a guardian holds out. */
void DeltaOff(Stance& s, Gear off)
{
	if (off == Gear::Ledger) { s.hand[0] = {29.f, -15.f, 2.f}; s.blade2 = {0.82f, 0.f, 0.57f}; }
	if (off == Gear::CoralBuckler) { s.hand[0] = {33.f, -17.f, 10.f}; s.blade2 = {0.25f, 1.f, 0.f}; }
}
/** A stance that says what the guardian will allow. Seen from across the arena before anything moves. */
void DeltaStance(Stance& s, int stance)
{
	switch (stance)
	{
	case 1: case 6: s.hand[0] = {40.f, -40.f, 14.f}; s.hand[1] = {40.f, 40.f, 14.f}; s.elbow = s.elbowL = 0.4f; s.chest.x = 6.f; s.pelvis.y = s.chest.y = s.head.y = 0.f; s.foot[0] = {10.f, -22.f, 0.f}; s.foot[1] = {10.f, 22.f, 0.f}; break; // two shut hands
	case 2: s.foot[0] = {-50.f, -17.f, 0.f}; s.foot[1] = {36.f, 18.f, 0.f}; s.toe[0] = -14.f; s.hip = {4.f, 0.f, -20.f}; s.pelvis = {-6.f, -14.f, 0.f}; s.chest = {-10.f, 10.f, 0.f}; break;                                      // held by one foot
	case 3: s.hand[1] = {6.f, 31.f, 46.f}; s.blade = {-0.40f, 0.25f, 0.88f}; s.edge = {0.88f, 0.f, 0.40f}; s.hand[0] = {30.f, -18.f, 12.f}; s.elbow = 0.8f; s.join = 0.f; break;                                             // to cut
	case 4: s.hand[1] = {29.f, 5.f, 34.f}; s.hand[0] = {27.f, -7.f, 38.f}; s.blade = {0.10f, 0.f, -1.f}; s.edge = {1.f, 0.f, 0.f}; s.elbow = s.elbowL = 0.7f; s.join = 0.f; s.pelvis.y = s.chest.y = s.head.y = 0.f; break;    // to press
	case 5: s.hand[1] = {-16.f, 32.f, -14.f}; s.blade = {-0.66f, 0.30f, -0.68f}; s.edge = {0.f, 1.f, 0.f}; s.hand[0] = {36.f, -10.f, 44.f}; s.elbowL = 0.6f; s.head.x = 10.f; s.join = 0.f; break;                              // to read out
	default: break;
	}
}

