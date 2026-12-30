// The Lensmaker. Two shutters stand in front of his glass, shut as modelled.
struct LensmakerBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		d.lidOn[0] = d.lidOn[1] = Joint::Head; d.lid = {17.f, 22.f, 17.f}; d.lidTurn = 112.f; d.lidRattle = 0.f;
		// A plumb line and a spare lens at his belt, then the tails of his coat.
		Hang(d, Joint::Pelvis, {14.f, -15.f, 4.f}, 26.f, 0.7f, {1.f, 0.f, 0.f}, 10.f); Hang(d, Joint::Pelvis, {11.f, 17.f, 4.f}, 20.f, 1.f, {1.f, 0.f, 0.f}, 10.f);
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Pelvis, {-14.f, s * 8.f, 2.f}, 42.f, 3.5f, {-1.f, 0.f, 0.f}, 11.f); }
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
