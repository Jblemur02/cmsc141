// How much a weapon of the second shore does in a minute against a guard, a strong man and a guardian, with its signature used well,
// measured against the plain weapon of its family in the same hands. Nobody may stand out by more than a quarter, and nobody may fall behind by more than a fifth.
//
// Every four seconds the other one strikes. Ren answers it the way his weapon likes it and uses the rest of the time for his own row of strokes.
// A plain weapon parries and plays the best of the same rows; that is what "the family" is here. Pass a name to see one weapon only, and a row and a number as well to be told every stroke.
#include "second.h"
using namespace ab;

namespace
{
// Meet: a cut of his own into the blow. Spell: it is a shot of fire, and he parries that. Read: round the first one, and a cut into the lifted arm of the next.
// Trade: he does not mind it at all.
enum class Answer { Parry, Block, Dodge, Meet, Spell, Read, Trade };
enum Where { Dry = 0, Water = 1, Rain = 2, Walls = 4, Pair = 8, Cast = 16, Dust = 32, Saddle = 64, Leaves = 128, Spirits = 256, Far = 512 };
// Leaves: he gives ground when Ren comes back at him. Spirits: every round one walks up from behind. Far: a second man stands a long way off.
// The row: L light, C one after a pause, H heavy, h heavy drawn back for half a second, t heavy the moment it can be, q a feint and a cut, J a jump and a cut, P a jump and a plunge, S sheathe, K light held down,
// s stand still, r run round him until it is armed, o the other man, if there is one, b dodge on the spot, E the pincer. Several rows are tried, and the best one counts.
struct Plan { Weapon w; Answer answer; const char* row; int where; };
const char* const kAny = "LLLH/HLLL/LLL/hLLL/HLL/hLL/h";
const char* const kDeep = "LLLH/HLLL/hLLL/HLL/hLL/h";      // for what begins with a heavy blow
const Plan kPlans[] = {
	{Weapon::BlueSpindle, Answer::Parry, kAny, Dry}, {Weapon::Lockjaw, Answer::Parry, kAny, Leaves}, {Weapon::Egret, Answer::Parry, "LLLHs/LLs/LLLs/sLLH", Water}, {Weapon::Millrace, Answer::Parry, "rLLL/rHLL/rLLLH/LLLHr/LLLr/HLLr/LLLHLLLr/hLLr/LhLr", Water},
	{Weapon::TeethOfTheWeir, Answer::Block, kAny, Water}, {Weapon::Rainsong, Answer::Parry, kAny, Rain}, {Weapon::RiceKnife, Answer::Parry, "hLLL/hLL/h", Dry}, {Weapon::TwinBanks, Answer::Parry, kAny, Pair},
	{Weapon::WellDiver, Answer::Parry, kDeep, Dry}, {Weapon::CaravanGuard, Answer::Block, kAny, Pair}, {Weapon::LongRoad, Answer::Parry, "rLLL/rHLL/rLLLH/rhLL/LLLHr/LLLr/HLLr/LLLHLLLr", Dry}, {Weapon::LongRoad, Answer::Trade, "LLL/HLL/HHH/LHL", Saddle}, {Weapon::DuneWolf, Answer::Dodge, kAny, Dust}, {Weapon::BrassMirage, Answer::Parry, kAny, Dry},
	{Weapon::Sandglass, Answer::Dodge, "bLLLH/bHLLL/bLLL/bhLLL/bhh", Dry}, {Weapon::QuarryTooth, Answer::Trade, kDeep, Dry}, {Weapon::TripHammer, Answer::Parry, "Htt/HttLLL/htt/httLLL/httH", Dry}, {Weapon::RiftLine, Answer::Parry, "HoHL/HoHLLL/hoh/hohL", Pair},
	{Weapon::AnvilSong, Answer::Meet, kAny, Dry}, {Weapon::Liftmaster, Answer::Parry, kAny, Dry}, {Weapon::StoneHeart, Answer::Block, kAny, Dry}, {Weapon::FaultReader, Answer::Parry, "hLLL/hLL/h", Dry},
	{Weapon::ColumnBreak, Answer::Parry, kAny, Walls}, {Weapon::PlumRain, Answer::Parry, "LLLLLLJLLLLL/LLLHJLLLLLLL/hJhhhh/hhJhhh/LLLJLLLLLLLL", Dry}, {Weapon::SapTap, Answer::Parry, kDeep, Dry}, {Weapon::BriarRose, Answer::Parry, "LLLK/LKH/LLLHLK/hLK/LKhh/LhLK/LhKH", Dry},
	{Weapon::MemoryLeaf, Answer::Parry, kAny, Dry}, {Weapon::PrunersMoon, Answer::Parry, kDeep, Dry}, {Weapon::Honeycomb, Answer::Parry, "hLLL/hLL/h", Dry}, {Weapon::BloodPlum, Answer::Dodge, "SLLLH/SHLLL/SLLL/Shh", Dry},
	{Weapon::Quicksilver, Answer::Parry, "qLL/qH/LLq/q/qh", Dry}, {Weapon::BeaconGlass, Answer::Parry, "hLLL/hLL/h", Walls}, {Weapon::MirrorGuard, Answer::Spell, kAny, Dry}, {Weapon::LighthouseKey, Answer::Parry, kDeep, Far},
	{Weapon::FoamRunner, Answer::Dodge, kAny, Water}, {Weapon::SilverThread, Answer::Parry, "HELLL/HLLLE/HELL", Pair}, {Weapon::NightWatch, Answer::Parry, kDeep, Spirits}, {Weapon::BrokenYoke, Answer::Parry, kDeep, Dry},
	{Weapon::Bookbinder, Answer::Parry, kAny, Cast}, {Weapon::PaleMargin, Answer::Read, kAny, Dry}, {Weapon::DebtCollector, Answer::Block, kDeep, Dry}, {Weapon::Boatwright, Answer::Parry, kDeep, Dry},
};
std::vector<std::string> Rows(const char* rows) { std::vector<std::string> v(1); for (const char* c = rows; *c; ++c) { if (*c == '/') { v.emplace_back(); } else { v.back() += *c; } } return v; }

struct Fight
{
	Yard y;
	int id = -1, other = -1;
	float t = 0.f, end = 0.f;
	bool tells = false;
	float leaving = 0.f, had = 0.f;      // for so long he still gives ground, and what he had lost when he began to
	size_t told = 0;
	explicit Fight(Weapon w) : y(w) {}

	Fighter& Him() { return y.Of(id); }
	void Go(float seconds) { for (float k = 0.f; k < seconds - 0.001f; k += 1.f / 60.f) { if (id >= 0) { Him().cool = 999.f; } if (other >= 0) { y.Of(other).cool = 999.f; } if (leaving > 0.f) { leaving = y.Lost(id) > had ? 0.f : leaving - 1.f / 60.f; Him().push = Norm(Flat(Him().pos - y.d.hero.pos)) * 160.f; } y.Tick(); t += 1.f / 60.f; if (tells) { Tell(); } } }
	bool Busy() const { const Hero& h = y.d.hero; return h.act == Act::Charge || (h.act == Act::Attack && h.mv && h.t < h.mv->chainAt) || h.act == Act::Pincer || h.act == Act::Sheathe || h.act == Act::Dodge; }
	void Done(float most = 2.f) { for (float k = 0.f; k < most && Busy(); k += 1.f / 60.f) { Go(1.f / 60.f); } }
	bool Room(float need) const { return t + need < end; }
	/** Walks up to him, as far as the weapon wants it. */
	void Near()
	{
		const Move& m = GetWeapon(y.arm).light[0];
		const float want = Him().radius + 40.f + Clamp(m.strikes[0].reach * 0.55f, 60.f, 170.f);
		y.in.lock = id;
		for (int i = 0; i < 40 && Dist2D(Him().pos, y.d.hero.pos) > want && y.d.hero.act != Act::Attack; ++i) { y.in.move = Norm(Flat(Him().pos - y.d.hero.pos)); Go(1.f / 60.f); }
		y.in.move = {};
	}
	void Tell()
	{
		static const std::map<Ev, const char*> n = {{Ev::Swing, "swing"}, {Ev::Hit, "hit"}, {Ev::HeroHit, "HURT"}, {Ev::Parry, "parry"}, {Ev::Block, "block"}, {Ev::GuardBreak, "BREAK"}, {Ev::Dodged, "dodged"}, {Ev::Sign, "sign"}};
		for (; told < y.log.size(); ++told)
		{
			const Event& e = y.log[told];
			const auto k = n.find(e.type);
			if (k != n.end()) { std::printf("%6.2f %-6s %3d %d %5.1f %-20s his guard %3.0f act %2d, mine %3.0f act %2d, %.0f cm\n", Dbl(t), k->second, e.a, e.b, Dbl(e.v), e.tag, Dbl(Him().guard), static_cast<int>(Him().act), Dbl(y.d.hero.guard), static_cast<int>(y.d.hero.act), Dbl(Dist2D(Him().pos, y.d.hero.pos))); }
		}
	}
	/** A press waits for the end of the stroke before it. So does he: until something new has begun. */
	void Begun(int swings) { for (int i = 0; i < 18 && y.seen[Ev::Swing] == swings; ++i) { Go(1.f / 60.f); } }
	void Light() { const int n = y.seen[Ev::Swing]; y.in.light = true; Go(1.f / 60.f); Begun(n); Done(); }
	void Heavy(float held) { const int n = y.seen[Ev::Swing]; y.in.heavy = y.in.heavyHeld = true; Go(held); y.in.heavyHeld = false; Go(1.f / 60.f); Begun(n); Done(); }
	void Stroke(char c)
	{
		const bool leaps = c == 'L' && y.Mem().armed > 0.f && (y.arm == Weapon::DuneWolf || y.arm == Weapon::FoamRunner);
		if (c != 't' && c != 's' && c != 'o' && c != 'K' && c != 'b' && c != 'r' && !leaps) { Near(); }
		switch (c)
		{
		case 'L': Light(); break;
		case 'H': Heavy(0.05f); break;
		case 'h': Heavy(0.5f); break;
		case 't': for (int i = 0; i < 40 && y.Mem().armed <= 0.f && y.d.hero.act == Act::Attack; ++i) { Go(1.f / 60.f); } Heavy(0.02f); break;
		case 'q': y.in.light = true; Go(0.05f); y.in.guard = y.in.guardHeld = true; Go(0.04f); y.in.guardHeld = false; Go(0.04f); Done(); Light(); break;
		case 'J': y.Jump(); Go(0.12f); y.in.light = true; Go(0.05f); for (int i = 0; i < 90 && y.in.airborne; ++i) { Go(1.f / 60.f); } Done(); break;
		case 'S': y.in.sheathe = true; Go(1.f / 60.f); Done(); break;
		case 'K': y.in.light = y.in.lightHeld = true; for (int i = 0; i < 240 && t < end - 0.3f && (i < 24 || y.Mem().step == 2); ++i) { Go(1.f / 60.f); } y.in.lightHeld = false; Go(0.05f); break;
		case 's': Done(); Go(0.65f); break;
		case 'r':
		{
			// Round him in a circle, close enough to be back at once, until the weapon has what it wants. The plain one runs as long.
			Done();
			if (y.Mem().armed > 0.2f) { break; }
			y.in.lock = -1; y.in.sprinting = true;
			for (int i = 0; i < 78 && y.Mem().armed <= 0.2f && t < end - 0.05f; ++i) { const Vec3 in = Flat(Him().pos - y.d.hero.pos); y.in.move = Norm(YawRight(DirYaw(in)) + Norm(in) * Clamp((Len2D(in) - 200.f) / 60.f, -0.8f, 0.8f)); Go(1.f / 60.f); }
			y.in.move = {}; y.in.sprinting = false; y.in.lock = id;
			break;
		}
		case 'b': if (y.Mem().armed > 0.f) { y.in.dodge = true; Go(0.2f); Done(); } break;
		case 'o': if (other >= 0) { std::swap(id, other); } break;
		case 'P': y.Jump(); Go(0.12f); y.in.heavy = true; Go(0.05f); for (int i = 0; i < 90 && y.in.airborne; ++i) { Go(1.f / 60.f); } Done(); break;
		case 'E': if (y.d.hero.charges > 0) { y.in.echo = true; Go(1.f / 60.f); Done(); } break;
		default: break;
		}
	}
	void Meets(const Plan& p, float t0)
	{
		Hero& h = y.d.hero;
		h.yaw = DirYaw(Him().pos - h.pos);
		if (p.answer == Answer::Spell) { y.Shoots(h.pos + YawDir(h.yaw) * 700.f, id, SF_Fire, 1100.f, 14.f); for (int i = 0; i < 90 && !y.d.shots.empty() && Dist2D(y.d.shots[0].pos, h.pos) > 150.f; ++i) { Go(1.f / 60.f); } y.in.guard = y.in.guardHeld = true; Go(0.14f); y.in.guardHeld = false; Go(0.1f); return; }
		if (p.where & Cast) { y.Of(id).mv = &GetFoe(Foe::Chanter).moves[0]; y.Of(id).act = Act::Attack; y.Of(id).t = 0.f; y.Of(id).hold = 2.6f; y.Of(id).serial = 96000u + static_cast<uint32_t>(y.log.size()); Go(0.1f); return; }
		y.Strikes(id, t0);
		if (other >= 0 && (p.where & Pair) && y.arm == Weapon::TwinBanks) { y.Strikes(other, t0 + 0.65f); }
		const Answer how = p.answer == Answer::Read ? y.Mem().armed > 0.f ? Answer::Meet : Answer::Dodge : p.answer;
		const float before = how == Answer::Parry || p.answer == Answer::Read ? 0.08f : how == Answer::Block ? 0.45f : how == Answer::Dodge ? 0.08f : p.answer == Answer::Meet ? 0.42f : 0.28f;      // a cut takes three tenths to arrive, and has to be there before his does
		if (how == Answer::Trade) { return; }
		if (p.answer == Answer::Read && how == Answer::Meet) { Go(0.1f); Light(); }      // and what still comes he parries
		// His arm may be slowed.
		for (int i = 0; i < 200 && Him().act == Act::Attack && (t0 - Him().t) / (Him().slow > 0.f ? 0.65f : 1.f) > before + 0.001f; ++i) { Go(1.f / 60.f); }
		if (Him().act != Act::Attack) { return; }
		switch (how)
		{
		case Answer::Parry: y.in.guard = y.in.guardHeld = true; Go(before + 0.05f); y.in.guardHeld = false; Go(1.f / 60.f); break;
		case Answer::Block: y.in.guard = y.in.guardHeld = true; Go(before + 0.10f); y.in.guardHeld = false; Go(1.f / 60.f); break;
		case Answer::Dodge: y.in.move = YawRight(h.yaw); y.in.dodge = true; Go(1.f / 60.f); y.in.move = {}; Done(0.6f); break;
		default: if (p.answer == Answer::Read) { y.in.guard = y.in.guardHeld = true; Go(before + 0.05f); y.in.guardHeld = false; Go(1.f / 60.f); } else { Light(); } break;
		}
	}
	/** Harm in one minute. */
	float Minute(const Plan& p, const std::string& row, int whom)
	{
		constexpr float kMuch = 200000.f;
		if (p.where & Walls) { for (const float s : {-1.f, 1.f}) { y.world.boxes.push_back({{s * 620.f - 20.f, -640.f, 0.f}, {s * 620.f + 20.f, 640.f, 400.f}}); y.world.boxes.push_back({{-640.f, s * 620.f - 20.f, 0.f}, {640.f, s * 620.f + 20.f, 400.f}}); } }
		if (whom == 2) { y.d.StartBoss(Boss::Bellkeeper, {230.f, 0.f, 0.f}, 180.f, {}, 1500.f, false); y.Run(0.05f); id = y.d.boss.fighter; }
		else { id = y.Put(whom ? Foe::Bulwark : p.where & Cast ? Foe::Chanter : Foe::Watchman, 230.f); }
		Him().hp = Him().maxHp = y.whole[id] = kMuch;
		if (p.where & Pair) { other = y.Put(Foe::Watchman, 200.f, 260.f, true, false, kMuch); }
		if (p.where & (Spirits | Far)) { other = y.Put(p.where & Far ? Foe::Watchman : Foe::Husk, p.where & Far ? 1100.f : -900.f, 0.f, true, false, kMuch); }
		y.d.hero.wading = (p.where & Water) != 0; y.d.raining = (p.where & Rain) != 0; if (p.where & Dust) { y.d.country = Region::OchreExpanse; }
		size_t at = 0;
		while (t < 60.f)
		{
			end = t + 4.f;
			if (p.where & Saddle)
			{
				// Two seconds and a bit of road, the pass, and what the time after it is good for.
				y.reins = false; y.in.mounted = true; y.in.pace = 1500.f; y.in.lock = -1;
				Him().pos = y.d.hero.pos + Vec3(3000.f, 0.f, 0.f);
				Go(2.2f);
				y.d.hero.yaw = 0.f; y.in.lock = id; Him().pos = y.d.hero.pos + Vec3(240.f, 0.f, 0.f);
				for (size_t i = 0; i == 0 || Room(0.4f); i = i % (row.size() - 1) + 1)
				{
					if (i > 0) { y.in.pace = 300.f; Him().pos = y.d.hero.pos + YawDir(y.d.hero.yaw) * 210.f; }
					const int n = y.seen[Ev::Swing];
					if (row[i] == 'H') { y.in.heavy = y.in.heavyHeld = true; Go(0.05f); y.in.heavyHeld = false; } else { y.in.light = true; }
					Go(1.f / 60.f); Begun(n); Done();
				}
				if (t < end) { Go(end - t); }
				continue;
			}
			Hero& h = y.d.hero;
			h.hp = 100.f; Him().cool = 999.f;
			if (other >= 0) { Fighter& o = y.Of(other); o.cool = 999.f; if (p.where & (Spirits | Far)) { o.pos = h.pos + YawDir(h.yaw) * (p.where & Far ? 1100.f : -900.f); } else if (o.act == Act::Free) { o.pos = y.arm == Weapon::CaravanGuard ? h.pos - YawDir(h.yaw) * 190.f : Him().pos + YawRight(h.yaw) * 190.f; } }
			Near();
			if (Him().act == Act::Free) { Meets(p, 0.75f); }
			if (p.where & Spirits) { y.Of(other).pos = h.pos - YawDir(h.yaw) * 230.f; }
			if (p.where & Leaves) { leaving = 0.7f; had = y.Lost(id); }
			at = 0;
			while (Room(0.45f)) { Stroke(row[at]); at = (at + 1) % row.size(); if (h.act == Act::Free) { Go(1.f / 60.f); } }
			Done();
			if (t < end) { Go(end - t); }
		}
		return y.Lost(id) * 60.f / t + (other >= 0 ? y.Lost(other) * 60.f / t : 0.f);
	}
};
} // namespace

int main(int argc, char** argv)
{
	// `test_arms_weight sap_tap hLLL 1` tells stroke by stroke how that row does against the strong man; one word more and it is the plain weapon.
	if (argc > 3)
	{
		std::unique_ptr<Mute> quiet;
		if (argc > 4) { quiet.reset(new Mute(FindArm(argv[1]))); }
		for (Plan p : kPlans) { if (p.w == FindArm(argv[1])) { if (argc > 4 && p.answer != Answer::Spell) { p.answer = Answer::Parry; } Fight f(p.w); f.tells = true; std::printf("%.0f\n", Dbl(f.Minute(p, argv[2], std::atoi(argv[3])))); } }
		return 0;
	}
	static const char* const kWhom[3] = {"guard", "elite", "guardian"};
	std::printf("  %-20s %-14s %21s %31s %31s\n", "harm in a minute", "family", kWhom[0], kWhom[1], kWhom[2]);
	for (const Plan& p : kPlans)
	{
		if (argc > 1 && std::string(argv[1]) != GetArm(p.w).id) { continue; }
		// Every weapon has the same riposte, and here it is only about what each does for itself. A riposte after a sidestep is what Pale Margin does for itself.
		static const float kFull = Tune().riposteReach;
		Tune().riposteReach = p.w == Weapon::PaleMargin ? kFull : 0.f;
		std::printf("  %-20s %-14s", GetArm(p.w).name, p.where & Saddle ? "in the saddle" : GetArm(p.w).family);
		for (int whom = 0; whom < 3; ++whom)
		{
			float plain = 0.f, same = 0.f, on = 0.f;
			int offs = 0;
			std::string best;
			{
				const Mute quiet(p.w);
				Plan q = p;
				if (q.answer != Answer::Spell) { q.answer = Answer::Parry; }
				// Nothing that is swung from a saddle gets past a shield, the pass alone does. There it is measured against the same lance on foot, and may well do less.
				const bool shield = (p.where & Saddle) && whom == 1;
				if (shield) { q.answer = Answer::Parry; q.where = Dry; }
				for (const std::string& row : Rows((p.where & Saddle) && !shield ? p.row : p.answer != Answer::Parry || std::string(p.row).find('E') == std::string::npos ? kAny : "HELLL/HLLLE/LLLHE")) { Fight f(p.w); plain = std::max(plain, f.Minute(q, row, whom)); }
				for (const std::string& row : Rows(p.row)) { Fight f(p.w); same = std::max(same, f.Minute(p, row, whom)); }
			}
			for (const std::string& row : Rows(p.row))
			{
				Fight f(p.w); const float n = f.Minute(p, row, whom);
				// With the signature: a row that leaves it out does not count while there is one that does not.
				const int went = f.y.Offs();
				if ((went >= 5 && offs < 5) || (n > on && (went >= 5 || offs < 5))) { on = n; offs = went; best = row; }
			}
			const float k = on / std::max(plain, 1.f);
			std::printf("  %5.0f %5.0f %5.0f %.2f%c %2d %-5s", Dbl(plain), Dbl(same), Dbl(on), Dbl(k), k < 0.8f || k > 1.25f ? '*' : ' ', offs, best.c_str());
			CHECKM((k >= 0.8f || ((p.where & Saddle) && whom == 1 && k >= 0.5f)) && k <= 1.25f, "%s against a %s: %.2f of its family", GetArm(p.w).name, kWhom[whom], Dbl(k));
		}
		std::printf("\n");
	}
	return Done("arms_weight");
}
