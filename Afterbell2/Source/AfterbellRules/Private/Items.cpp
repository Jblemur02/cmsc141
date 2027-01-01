#include "ab/Items.h"
#include <map>

namespace ab
{
const std::vector<ItemPart>& ItemOf(const std::string& look)
{
	static const std::map<std::string, std::vector<ItemPart>> all = {
		{"box", {{Piece::Chest, {}, {}, {0.62f, 0.52f, 0.55f}}}},
		{"crate", {{Piece::Crate, {}, {}, {0.44f, 0.52f, 0.4f}}}},
		{"sack", {{Piece::Sacks, {}, {}, {0.42f, 0.42f, 0.7f}}}},
		{"jar", {{Piece::Barrel, {}, {}, {0.42f, 0.42f, 0.46f}}}},
		{"basket", {{Piece::Barrel, {}, {}, {0.56f, 0.56f, 0.32f}}, {Piece::WeedTuft, {0.f, 0.f, 26.f}, {}, {0.3f, 0.3f, 0.3f}}}},
		{"bundle", {{Piece::Slab, {0.f, 0.f, 14.f}, {}, {0.05f, 0.13f, 0.3f}}, {Piece::Slab, {0.f, 0.f, 24.f}, {0.f, 14.f, 0.f}, {0.05f, 0.12f, 0.22f}}}},
		{"page", {{Piece::Slab, {0.f, 0.f, 4.f}, {0.f, 12.f, 0.f}, {0.08f, 0.055f, 0.06f}}}},
		{"ledger", {{Piece::Slab, {0.f, 0.f, 9.f}, {}, {0.10f, 0.075f, 0.18f}}}},
		{"lamp", {{Piece::LampLit, {0.f, 0.f, 8.f}, {}, {0.14f, 0.14f, 0.14f}}}},
		{"bowl", {{Piece::Pots, {}, {}, {0.4f, 0.4f, 0.4f}}}},
		{"drawer", {{Piece::Crate, {0.f, 0.f, 96.f}, {}, {0.55f, 0.62f, 0.24f}}, {Piece::Bollard, {33.f, 0.f, 104.f}, {-90.f, 0.f, 0.f}, {0.14f, 0.14f, 0.1f}}}},
		{"sign", {{Piece::Litter, {0.f, 0.f, 1.f}, {}, {0.8f, 0.8f, 1.f}}, {Piece::LooseSlab, {18.f, 0.f, 4.f}, {0.f, 40.f, 0.f}, {0.2f, 0.2f, 0.5f}}}},
		{"tracks", {{Piece::Gravel, {0.f, 0.f, 1.f}, {}, {0.5f, 0.9f, 1.f}}, {Piece::Gravel, {90.f, 14.f, 1.f}, {0.f, 30.f, 0.f}, {0.4f, 0.7f, 1.f}}}},
		{"wheel", {{Piece::Winch, {}, {}, {0.7f, 0.7f, 0.7f}}}},
		{"notice", {{Piece::Slab, {0.f, 0.f, 120.f}, {82.f, 0.f, 0.f}, {0.11f, 0.15f, 0.08f}}, {Piece::Bollard, {-6.f, 0.f, 0.f}, {}, {0.3f, 0.3f, 1.6f}}}},
		{"hat", {{Piece::Barrel, {}, {}, {0.62f, 0.62f, 0.05f}}, {Piece::Barrel, {0.f, 0.f, 4.f}, {}, {0.34f, 0.34f, 0.12f}}}},
		{"coil", {{Piece::Barrel, {}, {}, {0.7f, 0.7f, 0.16f}}, {Piece::Barrel, {0.f, 0.f, 15.f}, {}, {0.6f, 0.6f, 0.12f}}}},
		{"timber", {{Piece::BeamPole, {0.f, -96.f, 8.f}, {0.f, 90.f, 0.f}, {0.6f, 1.3f, 1.3f}}}},
		{"coin", {{Piece::FareCoin, {0.f, 0.f, 6.f}, {82.f, 0.f, 0.f}, {1.f, 0.7f, 0.7f}}}},
		{"bell", {{Piece::RegionBell, {0.f, 0.f, 22.f}, {}, {0.065f, 0.065f, 0.065f}}}},
		{"bucket", {{Piece::Barrel, {}, {}, {0.44f, 0.44f, 0.34f}}}},
		{"staff", {{Piece::Bollard, {-70.f, 0.f, 10.f}, {90.f, 0.f, 0.f}, {0.14f, 0.14f, 2.2f}}, {Piece::RegionBell, {66.f, 0.f, 12.f}, {}, {0.022f, 0.022f, 0.022f}}}},
		{"snow", {{Piece::SnowDrift, {}, {}, {0.34f, 0.34f, 0.5f}}}},
		{"scratch", {{Piece::LooseSlab, {0.f, 0.f, 5.f}, {0.f, 20.f, 0.f}, {0.34f, 0.34f, 0.6f}}, {Piece::FareCoin, {4.f, 0.f, 12.f}, {90.f, 0.f, 0.f}, {0.5f, 0.5f, 0.5f}}}},
		{"mound", {{Piece::Gravel, {0.f, 0.f, 6.f}, {}, {0.7f, 0.7f, 4.f}}, {Piece::LooseSlab, {-46.f, 12.f, 22.f}, {68.f, 0.f, 0.f}, {0.18f, 0.3f, 0.5f}}}},
		{"stalks", {{Piece::Reeds, {}, {}, {0.55f, 0.55f, 0.6f}}, {Piece::WeedTuft, {34.f, 8.f, 0.f}, {}, {0.7f, 0.7f, 1.f}}}},
		{"rack", {{Piece::Bollard, {0.f, -34.f, 0.f}, {}, {0.26f, 0.26f, 1.18f}}, {Piece::Bollard, {0.f, 34.f, 0.f}, {}, {0.26f, 0.26f, 1.18f}}, {Piece::BeamPole, {-3.f, -52.f, 80.f}, {0.f, 90.f, 0.f}, {0.325f, 0.3f, 0.3f}}, {Piece::BeamPole, {0.f, -52.f, 24.f}, {0.f, 90.f, 0.f}, {0.325f, 0.3f, 0.3f}}}},
		{"table", {}},
		{"dummy", {}},
	};
	static const std::vector<ItemPart> plain = {{Piece::Slab, {0.f, 0.f, 46.f}, {76.f, 0.f, 0.f}, {0.16f, 0.32f, 0.20f}}};
	const auto it = all.find(look);
	return it == all.end() ? plain : it->second;
}
} // namespace ab
