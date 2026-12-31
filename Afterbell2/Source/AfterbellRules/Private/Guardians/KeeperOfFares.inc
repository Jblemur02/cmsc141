// The Keeper of Fares. The four fingers of each hand are one lid: modelled half open, they close into the palm and stretch out from there.
struct KeeperOfFaresBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		d.lidOn[0] = Joint::HandL; d.lidOn[1] = Joint::HandR; d.lid = {-1.f, 0.f, -9.f}; d.lidAxis = {0.f, 1.f, 0.f}; d.lidTurn = -22.f; d.lidShut = 58.f; d.lidRattle = 0.f;
		// The pans of the beam on his shoulders, and his purse.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Chest, {-12.f, s * 55.f, 43.f}, 50.f, 0.9f); }
		Hang(d, Joint::Pelvis, {33.f, 14.f, -2.f}, 14.f, 1.2f, {1.f, 0.f, 0.f});
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
