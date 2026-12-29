// Data assets are matched to moves by id, so ids must be unique, and edits must reach the game.
#include "ab/Tables.h"
#include "check.h"
#include <set>
using namespace ab;
int main()
{
	std::set<std::string> ids;
	const std::vector<Move*> all = AllMoves();
	CHECKM(all.size() > 120, "%zu moves", all.size());
	for (const Move* m : all) { CHECKM(m->id[0] != 0 && ids.insert(m->id).second, "%s", m->id); for (const Strike& s : m->strikes) { CHECKM(s.t0 < s.t1 && s.t1 <= m->total + 0.001f, "%s window %.2f..%.2f of %.2f", m->id, static_cast<double>(s.t0), static_cast<double>(s.t1), static_cast<double>(m->total)); } }
	const float before = GetWeapon(Weapon::Refrain).light[0].strikes[0].damage;
	EditWeapon(Weapon::Refrain).light[0].strikes[0].damage = before + 5.f;
	CHECK(GetWeapon(Weapon::Refrain).light[0].strikes[0].damage == before + 5.f);
	return Done("tables");
}
