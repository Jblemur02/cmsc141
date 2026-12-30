// The Archivist. His shelf is skin that follows the chest.
struct ArchivistBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// Strips of paper that hang out under the shelf, and two at his belt.
		for (const float y : {-24.f, -8.f, 8.f, 24.f}) { Hang(d, Joint::Back, {-16.f, y, -50.f}, 34.f, 5.f, {-1.f, 0.f, 0.f}); }
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Pelvis, {14.f, s * 8.f, 5.f}, 46.f, 5.f, {1.f, 0.f, 0.f}, 9.f); }
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
