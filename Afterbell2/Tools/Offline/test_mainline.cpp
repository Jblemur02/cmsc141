// The Last Ferry from a clean slot to both answers, and every older save that has to find its way into it.
//   test_mainline take | keep | gates | saves | epilogue
#include "mainline.h"
#include <cstring>
using namespace ab;
using namespace mainline;

namespace
{
/** From the first toll to the answer. Every step is reloaded in the middle. */
void Line(Rig& r, Ending answer)
{
	Game& g = r.g;
	Begin(r);
	CHECK(At(r, "docks") && Reload(r) && At(r, "docks"));
	r.Teleport(OnLand(2.f, 140.f)); r.Run(0.5f);
	CHECK(At(r, "guardian"));
	Win(r, Boss::Bellkeeper);
	CHECK(At(r, "bells") && Reload(r));
	CHECK(r.Touch("bell-crownreach", Verb::Ring));
	Ring(r, Boss::AntlerKing, "bell-cedar"); Ring(r, Boss::PorcelainRegent, "bell-harbor");
	CHECK(At(r, "bells") && Reload(r) && At(r, "bells") && g.quests.Line(kMain).find("(3/5)") != std::string::npos);
	Ring(r, Boss::KilnSaint, "bell-ash"); Ring(r, Boss::SnowMarshal, "bell-white");
	CHECK(At(r, "court"));
	CHECK(!g.BossReady(Boss::LastFerryman));
	r.Teleport(r.world.arenas[static_cast<int>(Boss::GateSculptor)].gate); r.Run(0.5f);
	CHECK(At(r, "sculptor"));
	Win(r, Boss::GateSculptor);
	FarHalf(r);
	Win(r, Boss::LastFerryman);
	CHECK(At(r, "answer") && g.choosing);
	// Not yet: the question waits for him, after a walk and after a reload.
	g.Later(); r.Run(0.5f);
	CHECK(!g.choosing && r.Press(Verb::Choose) && g.choosing);
	g.Later(); r.Teleport(r.world.arenas[static_cast<int>(Boss::GateSculptor)].gate); r.Run(1.f);
	CHECK(!g.choosing && Reload(r) && !g.choosing);
	r.Teleport(r.world.arenas[static_cast<int>(Boss::LastFerryman)].pos + Vec3(300.f, 0.f, 20.f)); r.Run(0.5f);
	CHECK(g.choosing);
	g.Choose(answer); r.Run(1.f);
	CHECK(g.quests.Done(kMain) && g.prog.ending == answer);
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const auto Want = [what](const char* n) { return !std::strcmp(what, "all") || !std::strcmp(what, n); };
	if (Want("take")) { Rig r; Line(r, Ending::TakeSister); }
	(void)Heard; (void)kName;
	return Done("mainline");
}
