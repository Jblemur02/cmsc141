// The Cave Listener. Modelled with its ears up and out to the sides and its mouth shut. The ears fold back against the skull.
struct CaveListenerBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		d.lidOn[0] = d.lidOn[1] = Joint::Head; d.lid = {-1.f, 6.f, 9.f}; d.lidTurn = 70.f; d.lidRattle = 1.f;
		d.jaw = {4.f, 0.f, 0.f};
		// The longest strips of its skirt, in front and behind.
		Hang(d, Joint::Pelvis, {15.f, 0.f, 4.f}, 34.f, 4.f, {1.f, 0.f, 0.f}, 10.f); Hang(d, Joint::Pelvis, {-15.f, 0.f, 4.f}, 34.f, 4.f, {-1.f, 0.f, 0.f}, 10.f);
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
