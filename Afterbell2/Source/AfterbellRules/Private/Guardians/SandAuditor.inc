// The Sand Auditor.
struct SandAuditorBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// The tassels of the abacus.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Head, {14.f, s * 38.f, 28.f}, 23.f, 1.5f); }
		// The ledger that unfolds down his front: three lengths of paper, one below the other.
		Below(d, Below(d, Hang(d, Joint::Pelvis, {17.f, 0.f, 10.f}, 30.f, 4.f, {1.f, 0.f, 0.f}, 11.f), 30.f, 4.f, 11.f), 26.f, 4.5f, 9.f);
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
