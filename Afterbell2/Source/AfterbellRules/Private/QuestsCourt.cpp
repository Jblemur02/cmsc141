#include "SourceKit.h"

// The Hanging Court: what the masons are owed, an arch that somebody is afraid of, and a bucket that is seven hundred years late. The places are in PlacesCourt.cpp.
namespace ab
{
namespace
{
/** The second half of the deed: the bridge is up, and thirty-one men still stand beside it. */
void Unpaid(QuestLog& q)
{
	using namespace kit;
	QuestDef d; d.id = "unpaid"; d.name = "Unpaid"; d.kind = QuestKind::Deed; d.region = Region::HangingCourt; d.xp = 450; d.begins = "done:old-bridge";
	d.steps = {Talk("owed", "The bridge is up and the masons have not gone. Ask the mason's ghost what they are waiting for", "mason"),
		Wait("dark", "Wait at the masons' bench until it is dark enough for them to hold a pen", "night", OnLand(945.f, 632.f), 1100.f),
		Defend("write", "Keep the Court's men away from the bench until all thirty-one names are written", OnLand(944.f, 634.f), 1300.f, {{Foe::Halberdier, Foe::Slinger}, {Foe::Halberdier, Foe::Veiled, Foe::Slinger}}, "", "The list is torn. They have begun again at the first name. Go back to the bench."),
		Decide("roll", "Take the roll from the bench. Lay it on the heel stone, or wash it in the basin", "masons", "masons-roll")};
	d.change = "Thirty-one names have been settled at the foot of the bridge, one way or the other.";
	q.defs.push_back(d);

	ChoiceDef c; c.id = "masons"; c.quest = d.id; c.title = "Thirty-one names on one roll";
	c.question = "Cut into the bridge, the names are the masons' pay, and hold them here beside it for good. Washed off the page, nothing holds them, and nobody will ever know who built it.";
	ChoiceSide& pay = c.side[0]; pay.id = "names"; pay.target = "heel-stone"; pay.act = "Lay the roll on the heel stone";
	pay.text = "They cut their names into the bridge, all thirty-one. They are paid at last, and they stay to look at it.";
	pay.said = "Thirty-one chisels start at once. The scribe walks up and down behind them, and corrects the spelling."; pay.on = {LayerOf(Region::HangingCourt, 4)};
	ChoiceSide& rest = c.side[1]; rest.id = "rest"; rest.target = "ink-basin"; rest.act = "Wash the roll in the basin";
	rest.text = "The ink goes off into the water. The bridge stands without a name on it, and the masons may lie down.";
	rest.said = "The page comes up white. Behind you thirty-one men put down their tools, one after the other. Nobody drops his."; rest.on = {LayerOf(Region::HangingCourt, 5)};
	q.choices.push_back(c);

	FolkBook& f = q.folk;
	f.Say("mason", "at:unpaid=owed", {"She is up, and we are not gone. The Court paid us with a drop from the middle of the span, and burned the list. Half of us want the pay, half want to lie down. I am both."});
	f.Say("mason", "at:unpaid=dark", {"By day the pen falls through my hand. Wait for the night. We are heavier then."});
	f.Say("mason", "at:unpaid=write", {"Nineteen. Twenty. Who was twenty? He had a dog. Give me a moment."});
	f.Say("mason", "at:unpaid=roll", {"The stone or the water. You raised her, so you are the foreman now. I am sorry. It is a poor sort of job."});
	f.Say("mason", "done:a-bucket-full chose:masons=names", {"The boy came round the corner with his yoke, and nobody said a word. Then all of us said, there you are.", "Thirty-one, and mine is crooked. I did it myself, so I cannot even complain."});
	f.Say("mason", "chose:masons=names", {"Thirty-one, and mine is crooked. I did it myself, so I cannot even complain.", "We walk across her every evening. Nobody falls off. We are very proud of that."});
	f.Say("mason", "done:a-bucket-full", {"The boy came round the corner with his yoke, and nobody said a word. Then all of us said, there you are."});
	f.Say("shade-00", "chose:masons=names", {"Rurik. I set the heel stones. You will have walked on me."}); f.Say("shade-01", "chose:masons=names", {"Number twenty. The dog is on the wall as well. We voted."});
	f.Say("shade-02", "chose:masons=names", {"I cut mine very small. My wife always said that I take up too much room."}); f.Say("shade-03", "chose:masons=names", {"I read them in the evening, from the left. When I am through I am not tired, so I start again."});
	for (const char* id : {"shade-00", "shade-01", "shade-02", "shade-03"}) { f.Say(id, "active:unpaid", {"I had a name. It was short. People shouted it across the river."}); f.Only(id, "!chose:masons=rest"); }
	f.Only("mason", "!chose:masons=rest");
	f.Call("shade-00", "chose:masons=names", "Rurik, heel stones"); f.Call("shade-01", "chose:masons=names", "Nils, and his dog"); f.Call("shade-02", "chose:masons=names", "Jory, ropes"); f.Call("shade-03", "chose:masons=names", "Sten the younger, mortar");
	f.Say("scribe", "at:unpaid=roll", {"If they carve, I will check the spelling. If they wash it, I will not have read it. I would like you to know that I can do both."});
	f.Say("scribe", "chose:masons=names", {"Two Jorys and no Jarl. The Court's own list had two Jarls. I have written to nobody about it, with great satisfaction.", "They ask me to read it out on rest days. I do the dog as well."});
	f.Say("scribe", "chose:masons=rest", {"I have a page with nothing on it. I keep it with the others, in its place, between two men who were paid.", "It is quiet by the winches. I bring my lamp there to write. Nobody looks over my shoulder. I had not known that I would miss it."});
	const char* const rule = "The rule is brass. The soup is barley. Bring me only the rule.";
	f.Say("smith-court", "active:sky-measure chose:masons=names", {rule, "There is a wall of names down there. I found my own on it. No relation, I think. I stood up straighter all day."});
	f.Say("smith-court", "active:sky-measure chose:masons=rest", {rule, "They hung up their hammers before they went. No strings. That is how you can tell that they trusted the floor."});
	f.Say("smith-court", "active:sky-measure", {rule});
	f.Say("smith-court", "chose:masons=names ending:keep", {"There is a wall of names down there, and yours is not on it. I asked them about that. They say that you can still be thanked in person."});
	f.Say("smith-court", "chose:masons=rest ending:keep", {"They hung up their hammers before they went. I have not moved them. Somebody might come back for his, and then again he might not."});
	f.Say("smith-court", "ending:keep", {"There were two of you up there in the evening. I can count to two. I did not count aloud."});
	f.Say("smith-court", "chose:masons=names", {"There is a wall of names down there. I found my own on it. No relation, I think. I stood up straighter all day."});
	f.Say("smith-court", "chose:masons=rest", {"They hung up their hammers before they went. No strings. That is how you can tell that they trusted the floor."});
	f.Say("smith-court", "freed:cloud-winch", {"No more baskets of soldiers over our heads. One of them used to wave. I waved back with the tongs."});
	f.Say("@court", "chose:masons=names ending:take", {"There are thirty-one names on the bridge, and a dog. We looked for the one who raised it. He is not among them. Nobody can tell us why."});
	f.Say("@court", "chose:masons=rest ending:take", {"Nobody knows who built the bridge, and nobody knows who raised it. We sweep it on rest days, for both of them."});
	f.Say("@court", "ending:take", {"Were you ever on the bridge? I ask everybody. One of these days somebody will say yes."});
	f.Say("@court", "night", {"At night the Court is all lamps and no floor. Do not look at it while you walk."});
	f.Say("@court", "rain", {"Rain falls past the Court for a while before it falls on us. It is second-hand."});
	f.Say("@court", "chose:masons=names", {"Thirty-one names and a dog. My children read them out on the way over. It takes exactly as long as the bridge."});
	f.Say("@court", "chose:masons=rest", {"They say nobody knows who built it. It holds, though. That is a way of saying it.", "Five lamps on an empty bench. The wind never puts them out. I have given up explaining it."});
	f.Say("@court", "done:old-bridge", {"The bridge is up. My grandmother was right about it, and unbearable."});
	f.Say("@court", "", {"They built it so that nobody could leave. Then they moved in."});
	f.Sound("chose:masons=names night", OnLand(942.f, 611.f), "clatter", 13.f, 4000.f);
	f.Sound("chose:masons=rest night", OnLand(935.f, 625.f), "note", 19.f, 4000.f);
}

/** Archwalker. He fell off an arch once, and has inspected them from the side ever since. */
void TapTwice(QuestLog& q)
{
	using namespace kit;
	QuestDef d; d.id = "tap-twice"; d.name = "Tap Twice"; d.giver = "ondrej"; d.region = Region::HangingCourt; d.xp = 250; d.gift = Weapon::Archwalker;
	const auto Deck = [](float x) { return Vec3(x, 566.f, 175.6f) * kM; };
	const std::vector<Vec3> way = {OnLand(1095.f, 566.f), Deck(1084.f), Deck(1072.f), Deck(1060.f), Deck(1044.f)};
	d.steps = {Order("stones", "Tap the three marked stones on the arch in the order in which they were laid", {"heel-hill", "heel-gap", "crown-stone"}, "Ondrej shakes his head from the hillside. An arch begins at its heel on the hill, and is closed at the top."),
		Talk("answer", "Tell Ondrej how the arch sounded", "ondrej"),
		Escort("across", "Go across the arch ahead of Ondrej. He has not set foot on one for nine years", "ondrej", way, {}, "Ondrej has gone back to the last place with a wall. Give him a moment, and fetch him."),
		Talk("end", "He is standing at the end of the channel, above the gap. Hear what he says", "ondrej")};
	d.thanks = "Take the staff. I have been leaning on it for nine years, and it was never made for leaning."; d.change = "Three lamps burn on the arch that Ondrej has passed. He eats his bread up there now, in the middle."; d.on = {LayerOf(Region::HangingCourt, 7)};
	q.defs.push_back(d);

	FolkBook& f = q.folk;
	f.Ask("tap-twice", {"I tap everything twice. Once to ask, once in case it was only being polite.", "Somebody has to pass that arch, or they stop the water. Tap the three stones that carry it. First the heel on the hill, then the heel at the gap, then the crown.",
		"I would go myself. I have written that sentence in nine reports. I fell off one of these, you see. Not far. It was mostly the noise."});
	f.Say("ondrej", "at:tap-twice=stones", {"Hill, gap, crown. If one of them sounds like a pot, come back quickly, and do not run."});
	f.Say("ondrej", "at:tap-twice=answer", {"All three? Like a bell, or like a bell in a sack? Like a bell. Then it is sound, and I have no reason left to stand here. You go in front."});
	f.Say("ondrej", "at:tap-twice=across", {"Do not talk to me. No, do talk to me. No."});
	f.Say("ondrej", "at:tap-twice=end", {"I kept my eyes shut from the first heel to the crown. Then I noticed that I was counting your steps and not my own. It is quite a good arch, is it not?"});
	f.Say("ondrej", "done:tap-twice wind", {"In a wind they hum. A sound one hums low. I used to lie down flat and pretend that I was listening."});
	f.Say("ondrej", "done:tap-twice", {"Passed. I wrote it standing on the crown. The hand is a little shaky. I have put that down to the wind.", "People ask where my staff is. I say, on somebody else's arch."});
	f.Stand("ondrej", "done:tap-twice", Deck(1063.f), 90.f); f.Stand("ondrej", "at:tap-twice=end", Deck(1044.f), 180.f);
}

/** The boy was sent for water while they were working on the span. Nobody told him that it was over. */
void BucketFull(QuestLog& q)
{
	using namespace kit;
	QuestDef d; d.id = "a-bucket-full"; d.name = "A Bucket Full"; d.giver = "arne"; d.region = Region::HangingCourt; d.xp = 350; d.salvage = 8;
	d.steps = {Carry("water", "Carry the full bucket from the well to the hook under the masons' bench", {"water-bucket"}, "bench-water", true, "The bucket is empty. Arne has let it down again, and it stands by the well."),
		Clear("path", "Something has followed the drops back to the well. Clear the path, or he will never dare to walk it", "well-husks"),
		Talk("enough", "Arne will not leave the well until somebody says that it was enough. Tell him", "arne")};
	d.thanks = "Was it enough?"; d.change = "A bucket stands under the masons' bench. It is always full, and there is no ring under it."; d.on = {LayerOf(Region::HangingCourt, 6)};
	q.defs.push_back(d);

	FolkBook& f = q.folk;
	f.Ask("a-bucket-full", {"They said, run and fetch water. I ran. It was a nice day for it.", "When I came round the corner there was no bridge. So I thought, they will be thirsty when they are back up, and I went for another one.", "It goes through my hands now. Can you take it? The hook is under the bench. Not the left one. That one is for hats."});
	f.Say("arne", "at:a-bucket-full=water", {"Do not run with it. I ran with the first one. There was hardly anything left in it for them."});
	f.Say("arne", "at:a-bucket-full=path", {"There are three on the path. They have no buckets. I looked."}); f.Say("arne", "at:a-bucket-full=enough", {"Did they say it was enough? Say what they said. Say it the way they said it."});
	f.Say("arne", "done:a-bucket-full chose:masons=rest", {"Was it enough? You did not even spill. I always spill.", "They went without me. The scribe says that is the custom, somebody has to put the light out. I like being asked.", "I drink from the bucket myself now. It is good water. They were right about it."});
	f.Say("arne", "done:a-bucket-full", {"Was it enough? You did not even spill. I always spill.", "The big one ruffled my hair. It went right through. We laughed about it for a week.", "I still go to the well. I walk, now."});
	f.Stand("arne", "done:a-bucket-full", OnLand(951.4f, 629.6f), 200.f);
}
/** The weapons of the Court that nobody tells a long story about. */
void Sources(QuestLog& q, const World& w)
{
	using namespace kit;
	constexpr Region here = Region::HangingCourt;
	FolkBook& f = q.folk;
	Bounty(q, w, "pendulum", here, Weapon::Pendulum, "Every Eleventh Step",
		"Something swings on the south slope. Two carts and a shrine are broken, all at the height of a head. It begins south-west of this board. Bring an old hat.",
		OnLand(924.4f, 652.4f),
		{{OnLand(885.f, 600.f), "A dent in the rock at the height of a head. Eleven steps on there is another. Whoever it is has a very even walk. He goes on to the south-east."},
			{OnLand(855.f, 627.f), "Here he stood still and let it swing. There is a ring in the grass, as neat as a plate. The next dents go down the far side, still to the south."}},
		"swinging-man", "He swings the weight to the left and waits, quite politely, until it has come back.");
	q.defs.back().thanks = "The hat was not needed."; q.defs.back().change = "Nothing swings on the south slope. The dents are there for good.";
	f.Ask("sky-measure", {"I make hinges for doors with nothing behind them. The first thing that you need is the depth of the nothing.", "So, a pike with marks on it. I want a hazel shaft from the north slope, and the plumb line that hangs on the old channel.", "And my brass rule. Three sentries measure their soup with it, up behind the ruins."});
	Commission(q, w, "sky-measure", here, Weapon::SkyMeasure, "The Depth of Nothing", "smith-court",
		{{"a hazel shaft", OnLand(1020.f, 640.f), "cut"}, {"a mason's plumb line", Vec3(1050.f, 566.f, 175.6f) * kM, "climb"}, {"Hesk's brass rule", OnLand(965.f, 687.f), "guarded:rule-keepers"}},
		"Straight, marked, and it does not mind what is under it. I tied a string to it. You can take that off.");
	Cache(q, w, "falling-seal", here, Weapon::FallingSeal, "It Fell Through",
		{{OnLand(975.f, 600.f), "Seven paving stones are broken in a ring, and the middle one is clean. Something heavy landed here, and did not stay. It bounced to the north-east."},
			{OnLand(1003.f, 622.f), "A wall with a hole through it, and the print of half a seal beside the hole. It rolled on along the slope, toward the gap in the aqueduct."}},
		OnLand(1040.f, 585.f), "");
	q.defs.back().thanks = "Half a seal, on a shaft. Somebody has already asked himself what else it could be good for."; q.defs.back().change = "The seal has stopped falling.";
	f.Ask("updraft", {"I light the lamps of the bridge. For a hundred years there was no bridge, so my family lit them with a bow.", "Five of them, over the gap. The wind comes up out of there and takes hold of whatever flies. I count it on my fingers. Give it to the count of three."});
	const auto Lamp = [](float x, float y, float z) { return Vec3(x, y, z) * kM; };
	Marksman(q, w, "updraft", here, Weapon::Updraft, "Five Lamps over the Gap", "agda", Lamp(1066.f, 899.f, 298.f),
		{{Lamp(1044.f, 886.f, 303.f), {}, 0.f, 0}, {Lamp(1040.f, 900.f, 305.f), {}, 0.f, 0}, {Lamp(1034.f, 893.f, 306.f), {}, 0.f, 0}, {Lamp(1046.f, 912.f, 306.f), {}, 0.f, 0}, {Lamp(1036.f, 880.f, 304.f), Lamp(0.f, 0.f, 1.6f), 5.f, 0}},
		60.f, "wind");
	q.defs.back().thanks = "Five. My grandmother needed six arrows. I will tell her seven."; q.defs.back().change = "Five lamps burn over the gap, and Agda has an evening off.";
	f.Say("agda", "active:updraft", {"One finger, two fingers. Now. No, that was a big one that pretended to be small."});
	f.Say("agda", "done:updraft done:old-bridge", {"I could walk over and light them now. I do, on some days. Then I come back and light them again, from here.", "You waited for the wind. Most people argue with it."});
	f.Say("agda", "done:updraft", {"All five. On nights like that you can see where a bridge ought to be."});
}
} // namespace

void QuestsCourt(QuestLog& q, const World& w)
{
	Unpaid(q);
	TapTwice(q);
	BucketFull(q);
	Sources(q, w);
}
} // namespace ab
