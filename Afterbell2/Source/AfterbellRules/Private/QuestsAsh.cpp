#include "SourceKit.h"

// The Ash Steps: the crew or the molds, and a boy who cannot let go of his tongs. What stands for it in the world is in PlacesAsh.cpp.
namespace ab
{
namespace
{
/** The second half of the deed. It begins by itself when the street is clear, so whoever cleared it long ago is asked as well. */
void OneFire(QuestLog& q)
{
	using namespace kit;
	QuestDef d; d.id = "heat-for-one"; d.name = "Heat for One"; d.kind = QuestKind::Deed; d.region = Region::AshSteps; d.xp = 450; d.begins = "done:lower-streets";
	d.steps = {Talk("word", "Foreman Dace is staring at his furnaces. Ask him what is wrong now", "foreman"),
		Carry("coke", "Carry the last two baskets of coke to the valve house between forge and mold shed", {"coke-1", "coke-2"}, "valve-house"),
		Defend("pressure", "Hold the valve house while the pressure climbs. Husks go to whatever is warm", OnLand(352.f, -1088.f), 1300.f, {{Foe::Husk, Foe::Husk}, {Foe::Husk, Foe::Hound, Foe::Husk}}, "", "Nobody stood at the valve house and the pressure fell. Go back and hold it from there."),
		Decide("heat", "One main, two wheels. Turn the one for the forge or the one for the mold oven", "ash-heat")};
	d.change = "One fire burns on the Steps. The other place is cold, and everybody knows whose hand it was.";
	q.defs.push_back(d);

	ChoiceDef c; c.id = "ash-heat"; c.quest = d.id; c.title = "There is coke for one fire";
	c.question = "The hearth keeps eleven people in work, and cracks if it goes cold. The oven keeps forty years of molds from cooling in a night, and they burst if they do. Nobody will die of either.";
	ChoiceSide& forge = c.side[0]; forge.id = "crew"; forge.target = "wheel-forge"; forge.act = "Turn the wheel of the forge";
	forge.text = "The hearth stays lit and the crew stays on the Steps. By morning Master Gerrit's molds have cooled, and cracked.";
	forge.said = "Behind you the forge draws breath. In the shed the first mold goes, with a sound like a cup.";
	forge.on = {LayerOf(Region::AshSteps, 4)}; forge.off = {LayerOf(Region::AshSteps, 0)};
	ChoiceSide& oven = c.side[1]; oven.id = "molds"; oven.target = "wheel-oven"; oven.act = "Turn the wheel of the mold oven";
	oven.text = "The molds cool slowly and stay whole. By morning the hearth has cracked, and the crew has to look for other work.";
	oven.said = "The oven ticks as it warms. Down the lane somebody puts a hammer down, carefully, as if it could wake up.";
	oven.on = {LayerOf(Region::AshSteps, 5)}; oven.off = {LayerOf(Region::AshSteps, 0)};
	q.choices.push_back(c);

	FolkBook& f = q.folk;
	f.Say("foreman", "at:heat-for-one=word", {"You vented all three, and now all three are going cold. There is coke for one fire, and two people who need it. Come down to the valve house."});
	f.Say("foreman", "active:heat-for-one", {"I would decide it myself, but I work with both of them. That is not an excuse. It is only true."});
	f.Say("foreman", "chose:ash-heat=crew", {"I paid eleven people today. Gerrit held the door for them. Go and be kind to him, he will hate it.", "All four. I had written their names already."});
	f.Say("foreman", "chose:ash-heat=molds", {"I wrote eleven letters to the Coal Ramp, and they will take all eleven. I did not write that it was a pity.", "All four. I had written their names already."});
	f.Say("wenda", "active:heat-for-one", {"A hearth that goes cold cracks. A year to line it again. We do not have a year of dinners.", "Ask Gerrit as well. He is not wrong, which is annoying."});
	f.Say("wenda", "night", {"Night shift. The street is black and we are the only thing in it with a face."});
	f.Say("wenda", "chose:ash-heat=crew", {"Still lit. I lay my hand on it every morning, the way you would with a horse.", "Gerrit comes and stands by it. Nobody tells him to move."});
	f.Say("wenda", "chose:ash-heat=molds", {"We start at the Coal Ramp on Monday. Carrying, not casting. My hands do not know what to do on a Sunday now.", "The children each took a piece of the lining. For luck, they said. I let them."});
	f.Say("forge-hand", "chose:ash-heat=crew", {"First heat of the day is a hinge. Always a hinge. Do not ask, it is older than all of us."});
	f.Say("forge-hand", "chose:ash-heat=molds", {"I keep walking to the hearth when it rains. It is colder than the street."});
	f.Say("gerrit", "active:heat-for-one", {"If they cool in one night, they burst. I would go with them, but that is only how old men talk.", "Two hundred and six. Pump wheels, bell clappers, one door handle for my wife. Wenda needs that heat too. I know."});
	f.Say("gerrit", "rain", {"Rain and hot clay. Stand back. No, further back than that."});
	f.Say("gerrit", "chose:ash-heat=crew", {"Two hundred and six, and I know them all. I am drawing them from memory. I am at nine.", "They let me sit by the hearth. I count the hammers instead."});
	f.Say("gerrit", "chose:ash-heat=molds", {"All whole. The day a pump breaks on these Steps, I have the wheel for it. I blow the dust off every morning. There is no dust.", "Nobody left to pour them this year. Clay can wait. It is most of what clay does."});
	const char* const clapper = "The clapper is heavier on one side. That side is the front.";
	f.Say("smith", "active:foundry-bell chose:ash-heat=crew", {clapper, "I hear them in the forge again, flat on the third beat. I would miss it."});
	f.Say("smith", "active:foundry-bell chose:ash-heat=molds", {clapper, "Quiet in the lane. Gerrit lent me a mold for a hinge. Twenty years I have been cutting hinges by hand, like a fool."});
	f.Say("smith", "active:foundry-bell", {clapper});
	f.Say("smith", "done:stolen-tools chose:ash-heat=crew", {"I hear them in the forge again, flat on the third beat. I would miss it.", "Good steel. The lift runs again, by the way."});
	f.Say("smith", "done:stolen-tools chose:ash-heat=molds", {"Quiet in the lane. Gerrit lent me a mold for a hinge. Twenty years I have been cutting hinges by hand, like a fool."});
	f.Say("miner-02", "ending:keep", {"You came back past us with somebody. I did not ask. I put out two bowls."});
	f.Say("miner-04", "freed:slag-watch", {"Nobody shouts down from the slag watch any more. I had got used to being insulted before breakfast."});
	f.Say("@ash", "night", {"The slag glows at night. My children think that it is pretty. It is. Keep them away from it."});
	f.Say("@ash", "rain", {"It rains gray here. Give it an hour, then it rains wet."});
	f.Say("@ash", "chose:ash-heat=crew !ending:take", {"The forge bell goes at six again. I complain about it to everybody. I am very happy.", "Gerrit's shed is swept out. He swept it himself, twice."});
	f.Say("@ash", "chose:ash-heat=molds !ending:take", {"My brother poured for Wenda. He is learning to shovel. He says it is the same, only without the good part.", "Two hundred and six molds, all whole. I went to look. They are very quiet things."});
	// The crew stands at its hearth, or by the road with what it could carry.
	f.Stand("wenda", "chose:ash-heat=molds", OnLand(364.f, -1096.f), 200.f);
	f.Stand("forge-hand", "chose:ash-heat=molds", OnLand(366.f, -1097.4f), 230.f);
	f.Stand("gerrit", "chose:ash-heat=crew", OnLand(369.f, -1077.f), 70.f);
	f.Sound("chose:ash-heat=crew", OnLand(376.f, -1080.f), "hit_iron", 7.f, 5000.f);
	q.goods.push_back({"wenda", "chose:ash-heat=crew", "salvage", "A bag of hinges, still warm", 30});
	q.goods.push_back({"gerrit", "chose:ash-heat=molds", "salvage", "A pump wheel from the old mold", 30});
}

/** Tongs of Mercy. He pulled out two men and could not reach the third, and the third had a wife. */
void Tongs(QuestLog& q)
{
	using namespace kit;
	QuestDef d; d.id = "steady-hands"; d.name = "Steady Hands"; d.giver = "pilar"; d.region = Region::AshSteps; d.xp = 450; d.gift = Weapon::TongsOfMercy;
	const std::vector<Vec3> way = {OnLand(383.f, -1199.f), OnLand(367.f, -1189.f), OnLand(367.f, -1172.f), OnLand(362.f, -1160.f), OnLand(363.4f, -1144.4f)};
	d.steps = {Carry("salve", "Bring the jar of willow salve down from the second step. It is glass, so do not fall", {"salve-jar"}, "joss", true, "The jar is broken. Pilar has scraped together another. It stands where the first one stood."),
		Defend("breaths", "Stand by Joss while the salve works. Something on the slope has smelled him", OnLand(381.f, -1202.4f), 1100.f, {{Foe::Hound, Foe::Hound}, {Foe::Husk, Foe::Hound, Foe::Husk}}, "joss", "They got to him. Pilar has him behind the tent. Go back and stand closer."),
		Escort("walk", "Walk Joss down to the soot-marked widow. He wants to tell her himself", "joss", way, {"lane-husks"}, "Joss has sat down at the last place where nothing hurt. Go back and walk with him."),
		Talk("tell", "Hear what the widow has to say", "ash-widow")};
	d.thanks = "He slept. The tongs are yours, then. She will not have them in the house, and neither will he."; d.change = "Joss has the use of both hands. On the seventh day he splits the widow's wood with them, badly.";
	q.defs.push_back(d);

	FolkBook& f = q.folk;
	f.Ask("steady-hands", {"Do not touch anything until I have counted to ten. A burn lies to you for ten breaths, and then it tells.", "This is Joss. He pulled two men out of the slag with his rivet tongs, and his hands have closed round them. He will not let me cut the leather.",
		"There is willow salve on the second step, by the wall. One jar. I would go myself, but he counts along with me, and I do not want him to stop."});
	f.Say("pilar", "at:steady-hands=salve", {"The second step, by the wall. Walk down the stairs. I mean walk."});
	f.Say("pilar", "active:steady-hands", {"Seven. Eight. Do not talk to me at eight."});
	f.Say("pilar", "night", {"Nights are for listening. If I can hear all of them breathe, I sit down."});
	f.Say("pilar", "done:steady-hands", {"He slept. I counted to ten and then I just went on. I got quite far.", "Somebody ought to tie the men to the furnace, instead of the other way round. No. That came out wrong."});
	f.Say("joss", "at:steady-hands=breaths", {"It is cold. That is good, is it? She is counting. Do not let anything come up here before ten."});
	f.Say("joss", "active:steady-hands", {"I had hold of three. I had the third one by the belt. The belt was very old."});
	f.Say("joss", "done:steady-hands", {"I can hold a spoon. You would not believe how much there is to a spoon.", "I split her wood on the seventh day. She turns it round afterwards so that the good side shows."});
	f.Say("ash-widow", "at:steady-hands=tell", {"By the belt. I sewed that belt. Then somebody had hold of him, at the end. No, take the tongs away, please, before I ask to see them."});
	f.Say("ash-widow", "done:steady-hands", {"Joss comes on the seventh day. I do not need the wood. He needs somebody to need it.", "The Saint floods his own floor when the vents stay shut. Break a vent before it climbs to your knees."});
	f.Stand("joss", "done:steady-hands", OnLand(363.4f, -1144.4f), 60.f);
	f.Stand("joss", "at:steady-hands=tell", OnLand(363.4f, -1144.4f), 40.f);
}
/** The weapons of the Steps that nobody tells a long story about. */
void Sources(QuestLog& q, const World& w)
{
	using namespace kit;
	constexpr Region here = Region::AshSteps;
	FolkBook& f = q.folk;
	Bounty(q, w, "flint-chorus", here, Weapon::FlintChorus, "Lamps Without a House",
		"Four men have walked off the road at night, toward a lit window. There is no house there. The first lamp post stands downhill, south-east of this board.",
		OnLand(326.f, -1116.f),
		{{OnLand(270.f, -1060.f), "A lamp post, burning by day. The wick is cut at a slant, with a very good blade. The next light is up the slope, north-east of here."},
			{OnLand(285.f, -1040.f), "A second post. Two pairs of boots have waited here, back to back. Sparks have burned small holes in the grass, all the way along the slope to the east."}},
		"false-lamps", "Both lamps go out at the same moment. Steel strikes steel in the dark, and there are two of you.");
	q.defs.back().thanks = "Two sabers and no lamps. The board has been told."; q.defs.back().change = "The road is dark at night again, and nobody walks off it.";
	f.Ask("foundry-bell", {"A bell burst here once. My father heard it with his feet, he was that deaf. I would like to make one that nobody has to hang up.",
		"The clapper lies west of the ore tracks, and husks sit round it as if it were warm.", "I need a strap as well, there is one on the top step. And sand, from beside the first furnace."});
	Commission(q, w, "foundry-bell", here, Weapon::FoundryBell, "A Bell for One Hand", "smith",
		{{"the clapper of the burst bell", OnLand(329.f, -1243.f), "guarded:bronze-husks"}, {"a mule's shoulder strap", Vec3(438.6f, -1149.f, 136.f) * kM, "climb"}, {"a bag of furnace sand", OnLand(292.f, -1200.f), "dig"}},
		"Sand, bronze, leather. Now cover your ears. No, it is not loud. It only goes on for a long time.");
	Cache(q, w, "smoke-needle", here, Weapon::SmokeNeedle, "Under the Smoke",
		{{OnLand(410.f, -1106.f), "A needle, scratched into the brick, with a chimney over it. Whoever did it drew the smoke more carefully than the chimney. It blows to the north-east."},
			{OnLand(420.f, -1085.f), "The needle again, at the edge of the ash. It points back at the third furnace, at the side that nobody sees. Below it: WHEN IT BLOWS."}},
		OnLand(412.f, -1080.f), "wind");
	q.defs.back().thanks = "A rapier, wrapped in a wet cloth. The cloth is still wet."; q.defs.back().change = "The smoke behind the third furnace hides nothing any more. It goes on trying.";
	f.Ask("cinder-kite", {"I sell guns, so you can believe me: in ash the bow is better. Powder cakes. A string only gets dirty.", "The children lost six kites over the steps. Stand on the stone below the stairs and bring them down. The ash wind drags two of them about."});
	const auto Kite = [](float x, float y, float z) { return Vec3(x, y, z) * kM; };
	Marksman(q, w, "cinder-kite", here, Weapon::CinderKite, "Six Lost Kites", "gunsmith", OnLand(360.f, -1168.f),
		{{Kite(384.f, -1168.f, 133.f), {}, 0.f, 0}, {Kite(394.f, -1176.f, 136.f), Kite(0.f, 2.f, 0.f), 6.f, 0}, {Kite(376.f, -1190.f, 131.f), {}, 0.f, 0}, {Kite(396.f, -1160.f, 139.f), Kite(0.f, 2.f, 0.f), 5.f, 0}, {Kite(388.f, -1150.f, 134.f), {}, 0.f, 0}, {Kite(380.f, -1140.f, 131.f), {}, 0.f, 0}},
		50.f, "");
	q.defs.back().thanks = "Six. The children want to know whether you could also get the ball off the roof."; q.defs.back().change = "Six kites have gone back to six children. One of them had not noticed yet.";
	f.Say("gunsmith", "active:cinder-kite", {"The wind has already missed for you. You only have to miss it back."});
	f.Ask("redline", {"Four steps up with the ore, round the top, off the edge and back to the stone. Sixty seconds is a good run. I once did it with a cold.", "The poleaxe hangs in my hut. My uncle won it here. I have been trying to lose it to somebody since I was twelve."});
	RegionTrial(q, w, "redline", here, Weapon::Redline, "The Ore Run", "tilde", TrialKind::Race,
		{OnLand(355.f, -1157.f), Vec3(396.f, -1159.f, 128.f) * kM, Vec3(437.f, -1162.f, 136.f) * kM, Vec3(437.f, -1146.f, 136.f) * kM, OnLand(360.f, -1126.f), OnLand(340.f, -1160.f), OnLand(355.f, -1159.f)}, "", 60.f);
	q.defs.back().thanks = "Take it, take it. My uncle hung it so high that I need a chair to be ashamed of it."; q.defs.back().change = "Tilde runs with nothing on her mind, and is a second slower.";
	f.Say("tilde", "active:redline", {"The third step is the honest one. On the first two everybody is quick."});
	f.Say("tilde", "rain", {"Wet steps. I run them anyway. It is only the stopping that is difficult."});
	f.Say("tilde", "done:redline chose:ash-heat=molds", {"No more ore for the forge. I run up with nothing and down with nothing. It is still four steps.", "You were quicker than my uncle. I have told him. He is dead, he took it well."});
	f.Say("tilde", "done:redline", {"You were quicker than my uncle. I have told him. He is dead, he took it well."});
}
} // namespace

void QuestsAsh(QuestLog& q, const World& w)
{
	OneFire(q);
	Tongs(q);
	Sources(q, w);
}
} // namespace ab
