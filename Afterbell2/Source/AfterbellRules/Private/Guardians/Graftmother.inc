// The Graftmother. The skirt of roots follows her legs like any skirt.
struct GraftmotherBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// Four of the names in her crown.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Head, {12.f, s * 17.f, 46.f}, 14.f, 3.f); Hang(d, Joint::Head, {-10.f, s * 25.f, 48.f}, 14.f, 3.f); }
		// The apron, in two lengths.
		Below(d, Hang(d, Joint::Pelvis, {18.f, 0.f, 6.f}, 40.f, 3.5f, {1.f, 0.f, 0.f}, 14.f), 36.f, 3.5f, 14.f);
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
