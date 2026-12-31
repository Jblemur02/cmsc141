#pragma once
#include "ab/ArmSheet.h"
#include "Forge.h"

namespace ab
{
// The files that fill the book, one line for each weapon. The later one wins, so nobody has to touch another file.
void CoreRanged(ArmBook& b);         // RangedSigns.cpp: the first eight ranged weapons
void ArmsExamples(ArmBook& b);       // ArmsExamples.cpp: Pendulum, Seal Cutter and Millrace, in full
void ArmsFirst(ArmBook& b);          // ArmsFirst.cpp: melee of the first shore
void ArmsSecond(ArmBook& b);         // ArmsSecond.cpp: melee of the second shore, and the coin sling
void ArmsFar(ArmBook& b);            // ArmsFar.cpp: every other ranged weapon
} // namespace ab
