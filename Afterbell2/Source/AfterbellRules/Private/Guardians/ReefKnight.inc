// The Reef Knight. The long chain to the anchor is drawn by the cast. Only the ring and its last links are his.
struct ReefKnightBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// Weed and torn cloth: in front, behind and at both hips.
		Hang(d, Joint::Pelvis, {20.f, 0.f, 2.f}, 38.f, 4.f, {1.f, 0.f, 0.f}, 13.f); Hang(d, Joint::Pelvis, {-20.f, 0.f, 2.f}, 38.f, 4.f, {-1.f, 0.f, 0.f}, 13.f);
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Pelvis, {2.f, s * 23.f, 2.f}, 34.f, 4.f, {0.f, s, 0.f}, 13.f); }
		// The links on the ring round his left shin.
		Below(d, Hang(d, Joint::ShinL, {-14.f, 0.f, -34.f}, 9.f, 0.6f, {-1.f, 0.f, 0.f}), 9.f, 0.6f);
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
