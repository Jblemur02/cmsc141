// The melee weapons of the second shore and the coin sling. Each region has a file of its own.
#include "ArmsSecond.h"

namespace ab
{
void ArmsSecond(ArmBook& b)
{
	ArmsReed(b);
	ArmsOchre(b);
	ArmsBasalt(b);
	ArmsOrchard(b);
	ArmsMirror(b);
	ArmsStill(b);
}
} // namespace ab
