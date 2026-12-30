#pragma once
#include "ab/Quests.h"

namespace ab
{
/** The errands of the people who hand out bows, crossbows, slings and muskets. */
void RangedQuests(std::vector<QuestDef>& defs);
/** The trial in which only shots count. */
constexpr const char* kPowderRule = "powder";
} // namespace ab
