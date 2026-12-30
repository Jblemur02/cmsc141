#include "FarHands.h"

// What the main line needs in the world: the passenger list in the Court, the gates to the lake, the three places of the archive, and how Crownreach looks when it has answered.
namespace ab
{
namespace
{
/** A gate over a road, with two leaves. Shut until five bells of the second shore agree. */
void Gate(Settler& s, const Vec3& at, float yaw)
{
	s.PutAt(Piece::CrossingGate, at, yaw);
	for (const float k : {-1.f, 1.f})
	{
		s.PutAt(Piece::CrossingLeaf, at + YawRight(yaw) * (k * 258.f), k > 0.f ? yaw + 180.f : yaw, {1.f, 1.f, 1.f}, Layer::StillwaterShut);
		s.PutAt(Piece::CrossingLeaf, at + YawRight(yaw) * (k * 240.f) + YawDir(yaw) * 60.f, yaw - 90.f, {1.f, 1.f, 1.f}, Layer::StillwaterOpen);
		s.PutAt(Piece::Torch, OnLand((at.x + YawRight(yaw).x * k * 820.f - YawDir(yaw).x * 300.f) / kM, (at.y + YawRight(yaw).y * k * 820.f - YawDir(yaw).y * 300.f) / kM), yaw + 180.f);
	}
}
} // namespace

void StoryPlaces(World& w)
{
	// The passenger list, on the way from the Sculptor's yard to the empty floor of the Ferryman.
	{
		Settler s(w, Region::HangingCourt, 4101u);
		const Vec3 yard = w.arenas[static_cast<int>(Boss::GateSculptor)].pos;
		s.PutAt(Piece::NameWall, yard + Vec3(-1390.f, 760.f, 0.f), 180.f, {0.4f, 0.3f, 0.52f});
		s.Discovery("note-torn-list", "A passenger list", yard + Vec3(-1260.f, 700.f, 4.f), "Dated seven years ago. Your name, struck out. Beside it: fare received. Who paid it has been torn off.");
		s.Discovery("note-ledger", "The ledger", yard + Vec3(-1260.f, -700.f, 4.f), "The ledger, open at your page.");
	}
	// Every road to the lake has a gate, and they all open together. They stand just inside the reach.
	{
		Settler s(w, Region::StillwaterReach, 4102u);
		struct Pass { float x, y, yaw; const char* clerk; const char* name; };
		for (const Pass& g : {Pass{-318.6f, 4890.f, 71.f, "gate-clerk-basalt", "Clerk of the west gate"}, Pass{799.f, 5128.f, -166.f, "gate-clerk-mirror", "Clerk of the coast gate"}, Pass{-483.f, 5129.4f, 177.f, "", ""}, Pass{733.f, 4928.6f, 15.f, "", ""}, Pass{264.1f, 4202.5f, 79.f, "", ""}})
		{
			// The way into the reach goes through the gate from its back to its face.
			const Vec3 at = OnLand(g.x, g.y);
			Gate(s, at, g.yaw);
			if (*g.clerk) { const Vec3 p = at - YawDir(g.yaw) * 420.f + YawRight(g.yaw) * 360.f; Thing& t = s.Person(g.clerk, g.name, OnLand(p.x / kM, p.y / kM), 5, "Closed for counting."); t.yaw = g.yaw + 180.f; }
		}
	}
	// The archive: three drawers in the street of lists, a page on the roofs, a box on the water, and the table where a copyist puts it all together.
	{
		Settler s(w, Region::StillwaterReach, 4103u);
		const Vec2 line[] = {{-30.f, 5130.f}, {-64.7f, 5172.3f}, {-86.9f, 5201.1f}, {-115.5f, 5281.2f}};
		const auto Beside = [&line](float at, float off, float& yaw) { int i = 0; for (; i < 2; ++i) { const float n = std::hypot(line[i + 1].x - line[i].x, line[i + 1].y - line[i].y); if (at <= n) { break; } at -= n; } const Vec3 d = Norm(Vec3(line[i + 1].x - line[i].x, line[i + 1].y - line[i].y, 0.f)); yaw = DirYaw(d) + (off > 0.f ? -90.f : 90.f); const Vec3 p = Vec3(line[i].x, line[i].y, 0.f) + d * at + YawRight(DirYaw(d)) * off; return OnLand(p.x, p.y); };
		struct Drawer { const char* id; const char* name; float at, off; };
		for (const Drawer& d : {Drawer{"index-shore", "The drawer of shores", 50.f, -4.6f}, Drawer{"index-hour", "The drawer of hours", 86.f, 4.8f}, Drawer{"index-year", "The drawer of years", 128.f, -4.6f}})
		{
			float yaw = 0.f;
			const Vec3 p = Beside(d.at, d.off, yaw);
			s.PutAt(Piece::Crate, p, yaw, {0.7f, 1.3f, 1.7f});
			w.AddThing(ThingKind::Relic, d.id, d.name, Region::StillwaterReach, p + YawDir(yaw) * 48.f, yaw, "drawer");
		}
		float yaw = 0.f;
		const Vec3 desk = Beside(20.f, -4.4f, yaw);
		s.PutAt(Piece::Crate, desk, yaw, {0.9f, 1.9f, 0.78f}); s.PutAt(Piece::Pots, desk + Vec3(0.f, 0.f, 78.f) + YawRight(yaw) * 62.f, yaw, {0.3f, 0.3f, 0.3f});
		w.AddThing(ThingKind::Relic, "copy-table", "the copyist's table", Region::StillwaterReach, desk + YawDir(yaw) * 60.f, yaw, "table").reach = 260.f;
		const Vec3 seat = Beside(16.6f, -4.f, yaw);
		s.Person("copyist", "Yori, copyist", seat, 3, "I copy the lists. I have never read one.").yaw = yaw;

		const Thing* top = w.FindThing("note-count");
		w.AddThing(ThingKind::Relic, "loft-page", "The page on the line", Region::StillwaterReach, (top ? top->pos : Vec3()) + Vec3(-240.f, -180.f, 0.f), 40.f, "notice");

		const Vec3 barge(-4.f * kM, 5202.f * kM, 28.f * kM);
		// It rides low after seven years, and that is as well: the box can be reached from the water, and whoever stands inside walks out over the side with it.
		s.PutAt(Piece::PaperBarge, barge, 100.f, {1.4f, 1.4f, 0.34f});
		w.AddThing(ThingKind::Relic, "barge-box", "the box of receipts", Region::StillwaterReach, barge + Vec3(0.f, 0.f, 11.f), 100.f, "box").reach = 360.f;

		// The press on the terrace, where every list was written once and copied ever after.
		const FarPlot& t = s.Find("archivist");
		const Vec3 press = t.pos + YawDir(t.yaw + 189.f) * (t.radius - 210.f);
		s.PutAt(Piece::Crate, press, t.yaw + 9.f, {1.1f, 1.5f, 0.8f}); s.PutAt(Piece::Winch, press + Vec3(0.f, 0.f, 80.f), t.yaw + 9.f, {0.45f, 0.45f, 0.45f});
		s.Discovery("note-manifest", "The first manifest", press + YawDir(t.yaw + 9.f) * 130.f + Vec3(0.f, 0.f, 4.f), "One boat, seven years ago.");
	}
	// Crownreach, when it keeps what it knows: paper boats with lamps on the harbor, and names on lines across the market.
	{
		Settler s(w, Region::Crownreach, 4104u);
		const auto Put = [&s](Piece p, const Vec3& at, float yaw, float k) { s.PutAt(p, at, yaw, {k, k, k}, Layer::CityRemembers); };
		for (int i = 0; i < 14; ++i) { const float a = 26.f * static_cast<float>(i), x = -92.f + 14.f * static_cast<float>(i); Put(i % 3 == 1 ? Piece::PaperBoats : Piece::LakeLamp, Vec3(x, 198.f + 9.f * std::sin(a * kDeg * 3.f), 0.f) * kM, a, 0.9f); }
		for (const float y : {-60.f, -8.f, 44.f, 96.f}) { for (const float x : {-4.4f, 4.4f}) { Put(Piece::LampLit, OnLand(x, y + 6.f), 0.f, 0.5f); } }
		Put(Piece::PageLines, OnLand(-10.5f, 149.f), 90.f, 0.62f); Put(Piece::PageLines, OnLand(10.5f, 141.f), 90.f, 0.62f);
		// Beside the second stall below the tower. Her prices know which ending it is.
		w.AddThing(ThingKind::Resident, "fruit-seller", "Hisa, fruit", Region::Crownreach, OnLand(5.2f, -74.4f), 180.f, "Plums for the road.").look = 3;
		// The other answer has one more passenger, and nobody on the quay knows whose she is.
		Thing& her = w.AddThing(ThingKind::Resident, "sister-ashore", "Your sister", Region::Crownreach, OnLand(-6.f, 158.f), 180.f, "You look older. Seven years, they tell me.");
		her.look = 24;
	}
}
} // namespace ab
