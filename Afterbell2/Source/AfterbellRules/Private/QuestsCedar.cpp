#include "SourceKit.h"

// Cedar Vale: the shrine road and its blind spirit. What stands for it in the world is in PlacesCedar.cpp.
namespace ab
{
void QuestsCedar(QuestLog& q, const World& w)
{
	using namespace kit;
	constexpr Region here = Region::CedarVale;
	std::vector<Vec3> ring = {OnLand(236.f, 905.f)};
	for (int i = 0; i < 5; ++i) { const Vec3 d = YawDir(72.f * static_cast<float>(i)) * 5.5f; ring.push_back(OnLand(236.f + d.x, 905.f + d.y)); }
	RegionTrial(q, w, "root-and-branch", here, Weapon::RootAndBranch, "Root and Branch", "cedar-monk", TrialKind::Puzzle, ring, "", 100.f);
	q.folk.Ask("root-and-branch", {"Five lamps, for the five cedars that were here before the shrine.", "They light in the order the trees fell. Whoever can say it after them may have the sickle that felled the last."});
}
} // namespace ab
