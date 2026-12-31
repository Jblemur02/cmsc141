// The Lock Warden. The gate on his back is two leaves in a frame, like those of a canal lock. They swing backwards, away from him.
struct LockWardenBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// The leaves: hinged at the posts, shut as modelled.
		d.lidOn[0] = d.lidOn[1] = Joint::Back; d.lid = {1.f, 26.f, 24.f}; d.lidTurn = -100.f; d.lidRattle = 0.f;
		// The stone weights on the ropes, outside the posts.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Back, {0.f, s * 40.f, 64.f}, 36.f, 0.7f); }
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
