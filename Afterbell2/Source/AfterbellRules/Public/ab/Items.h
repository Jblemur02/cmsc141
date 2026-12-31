#pragma once
#include "ab/World.h"

namespace ab
{
/** One of the pieces that a loose thing is put together from, in centimetres from the ground it stands on. */
struct ItemPart { Piece piece = Piece::Crate; Vec3 at; Rot rot; Vec3 scale{1.f, 1.f, 1.f}; };
/**
 * What a Relic looks like, by the word in its text. For things that are carried: box, crate, sack, jar, basket, bundle, page, ledger, lamp, bowl.
 * For things that stay: drawer, sign, scratch, mound, stalks, tracks, wheel, notice, rack, table. A word nobody knows is a small standing slab, and "table" and "dummy" show nothing.
 */
AFTERBELLRULES_API const std::vector<ItemPart>& ItemOf(const std::string& look);
} // namespace ab
