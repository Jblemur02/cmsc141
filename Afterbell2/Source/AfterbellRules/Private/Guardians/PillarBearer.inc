// The Pillar Bearer. His hill of stone is skin that follows the chest.
struct PillarBearerBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// The rest of the pillar, on the end of what he strikes with.
		Extra(d, Joint::Grip, BearerPillar);
		// Two broken chains under the load.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Back, {-14.f, s * 22.f, -34.f}, 26.f, 0.6f, {-1.f, 0.f, 0.f}); }
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
