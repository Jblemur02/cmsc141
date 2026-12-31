// The Copper Herdsman.
struct CopperHerdsmanBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// Three bells on his belt.
		for (const float y : {-15.f, 0.f, 15.f}) { Hang(d, Joint::Pelvis, {18.f, y, 8.f}, 22.f, 0.8f, {1.f, 0.f, 0.f}, 13.f); }
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
