// The sculpted bodies of the twelve of the far shore. Part of FigureParts.cpp. Everything that belongs to one of them alone is in its own file,
// so that several people can work on them at once: Guardians/NAME.inc for the rules, People/NAME.inc for the measurements,
// Tools/Art/people/guardian/NAME.py for the sculpture and Content/Afterbell/Import/People/rows/NAME.json for its surfaces.

/** Hangs something on a joint. See Hanging. Returns its number. */
int Hang(FigureDef& d, Joint on, const Vec3& at, float length, float air, const Vec3& out = {}, float clear = 0.f)
{
	for (int i = 0; i < kHangs; ++i)
	{
		Hanging& h = d.hang[static_cast<size_t>(i)];
		if (h.on != Joint::Count) { continue; }
		h.on = on; h.at = at; h.length = length; h.air = air; h.out = Norm(out, {}); h.clear = clear;
		return i;
	}
	return -1;
}
/** The next link of a chain, or the next length of a long cloth. It has the same way out as the one above it and bends less, or cloth would fold like a ruler. */
int Below(FigureDef& d, int above, float length, float air, float clear = 0.f)
{
	if (above < 0) { return -1; }
	const Hanging up = d.hang[static_cast<size_t>(above)];
	const int i = Hang(d, up.on, {}, length, air, up.out, clear);
	if (i >= 0) { d.hang[static_cast<size_t>(i)].after = above; d.hang[static_cast<size_t>(i)].most = 45.f; }
	return i;
}

#include "Guardians/LockWarden.inc"
#include "Guardians/BasketMaker.inc"
#include "Guardians/SandAuditor.inc"
#include "Guardians/CopperHerdsman.inc"
#include "Guardians/PillarBearer.inc"
#include "Guardians/CaveListener.inc"
#include "Guardians/Graftmother.inc"
#include "Guardians/WaxNotary.inc"
#include "Guardians/Lensmaker.inc"
#include "Guardians/ReefKnight.inc"
#include "Guardians/Archivist.inc"
#include "Guardians/KeeperOfFares.inc"

#define AB_GUARDIANS(X) X(LockWarden) X(BasketMaker) X(SandAuditor) X(CopperHerdsman) X(PillarBearer) X(CaveListener) X(Graftmother) X(WaxNotary) X(Lensmaker) X(ReefKnight) X(Archivist) X(KeeperOfFares)
bool GuardianGear(Gear g, Builder& b)
{
#define AB_ONE(Name) if (Name##Body::Arm(g, b)) { return true; }
	AB_GUARDIANS(AB_ONE)
#undef AB_ONE
	return false;
}
/** Nothing of the rigid figure stays on a sculpted one. */
void Sculpted(Look l, FigureDef& d)
{
	d.giant = true;
	for (KitMesh& k : d.parts) { k = {}; }
	switch (l)
	{
#define AB_ONE(Name) case Look::Name: Name##Body::Shape(d); break;
	AB_GUARDIANS(AB_ONE)
#undef AB_ONE
	default: break;
	}
}
#undef AB_GUARDIANS
