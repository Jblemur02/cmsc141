// The Wax Notary.
struct WaxNotaryBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// The stole: both ends in two lengths.
		for (const float s : {-1.f, 1.f}) { Below(d, Hang(d, Joint::Chest, {14.6f, s * 10.4f, 2.f}, 30.f, 3.f, {1.f, 0.f, 0.f}, 11.f), 27.f, 3.f, 11.f); }
		// The ribbons with their seals at his hips.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Pelvis, {15.f, s * 16.f, 4.f}, 40.f, 4.f, {0.8f, s * 0.6f, 0.f}, 11.f); }
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
