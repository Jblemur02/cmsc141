// The Basket Maker. The lid in her left hand is part of the skin and follows that hand.
struct BasketMakerBody
{
	/** What opens, swings or comes loose once the body has been sculpted. Every hinge and hook must lie where the file has it: test_bodies compares them. */
	static void Shape(FigureDef& d)
	{
		// Her knife and a bundle of split canes, on cords at the rim of the basket.
		for (const float s : {-1.f, 1.f}) { Hang(d, Joint::Pelvis, {4.f, s * 35.f, 2.f}, 26.f, 1.2f, {0.f, s, 0.f}); }
	}
	/** Models of the weapons, if they are to be made anew here. True when `g` was one of them. */
	static bool Arm(Gear, Builder&) { return false; }
};
