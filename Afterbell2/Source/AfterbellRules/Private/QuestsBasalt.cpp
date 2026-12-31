#include "SourceKit.h"

// The Basalt March: "Two Hands' Width", its errands and its people. What stands for it in the world is in PlacesBasalt.cpp.
namespace ab
{
using namespace kit;
namespace
{
constexpr Region kHere = Region::BasaltMarch;

/** Shore up the quarry, mend the lift, and decide which of two roofs gets the last timber. */
void TwoHands(QuestLog& q)
{
	QuestDef d;
	d.id = "two-hands"; d.name = "Two Hands' Width"; d.giver = "basalt-foreman"; d.kind = QuestKind::Deed; d.region = kHere; d.xp = 450;
	d.steps = {
		Order("props", "Ride down the shafts and turn the three screw props on the ledges beside them, the lowest first", {"prop-low", "prop-mid", "prop-high"}, "The low one jumps out again and takes the others with it. Lowest first."),
		Carry("rope", "Take the new lift rope from the rack in Rimside, down the rim lift, to the winch at the second shaft", {"lift-coil"}, "lift-winch"),
		Defend("hold", "Hold the winch while Jonna splices the rope. Hammering carries, and the west ramp has heard it", OnLand(-968.f, 4506.f), 1500.f, {{Foe::Husk, Foe::Husk}, {Foe::Husk, Foe::Halberdier}, {Foe::Husk, Foe::Husk, Foe::Halberdier}}, "rope-hand", "They have cut the splice open again. Go back to the winch."),
		Decide("timber", "Carry the last timber on the pit floor to the caravan's gallery, or to the quarrymen's tunnel", "last-timber", "last-timber"),
		Make("slate", Goal::Befriend, "Stand still at the foot of the second shaft. The lift comes down, and somebody with horns is in it")};
	d.steps.back().targets = {GetMount(Mount::Slate).id};
	d.mount = static_cast<int>(Mount::Slate); d.stands = OnLand(-984.f, 4587.f); d.faces = 100.f;
	d.quiet = {"basalt-bench"};
	d.thanks = "It moved again last night. One hand. The props moved with it, all three."; d.change = "The goods lift runs from the ledge to the floor, the west ramp is quiet, and one of the two galleries is a short cut for good.";
	q.defs.push_back(d);

	ChoiceDef c;
	c.id = "last-timber"; c.quest = "two-hands"; c.title = "One timber, two roofs";
	c.question = "Everybody is out of both. The floor will move again tonight, and the roof without a timber comes down: on sixty bales, or on forty envelopes of winter pay.";
	c.side[0] = {"goods", "gallery-pit", "Set it in the caravan's gallery", "The bales come up to Rimside. The winter pay stays under the stone, and the crew works until spring for bread.", "It takes the weight with a groan. Thirty meters off the other roof sits down, quite gently, like a tired man.", {LayerOf(kHere, 4), LayerOf(kHere, 5)}, {LayerOf(kHere, 0)}, {}, {}, ""};
	c.side[1] = {"pay", "tunnel-pit", "Set it in the quarrymen's tunnel", "Forty people get their winter. The caravan has crossed the salt for nothing, and stays to carry stone.", "It takes the weight with a groan. Thirty meters off the other roof sits down, and for a while it smells of thistle oil.", {LayerOf(kHere, 4), LayerOf(kHere, 6)}, {LayerOf(kHere, 0)}, {}, {}, ""};
	q.choices.push_back(c);

	FolkBook& f = q.folk;
	f.Lock("gallery-pit", "!chose:last-timber=pay", "Stone from the floor to the roof"); f.Lock("gallery-rim", "!chose:last-timber=pay", "Stone from the floor to the roof");
	f.Lock("tunnel-pit", "!chose:last-timber=goods", "Stone from the floor to the roof"); f.Lock("tunnel-east", "!chose:last-timber=goods", "Stone from the floor to the roof");
	for (const char* id : {"gallery-pit", "gallery-rim", "tunnel-pit", "tunnel-east"}) { f.Lock(id, "!open:last-timber", "The roof is talking. Not before it is propped"); }
	f.Lock("source-stone", "done:two-hands", "It hangs still. It will wake when the lift runs");

	f.Ask("two-hands", {"You see the floor down there? Yesterday it was two hands further left.", "The fault breathes, the shafts go crooked, the rope parts. A caravan was in the lower gallery when it did. They climbed out. Their goods did not.", "Three props on three ledges, beside the second shaft. Somebody has to turn them in, the lowest first. My people measure well and climb badly."});
	f.Hail("basalt-foreman", "!active:two-hands !done:two-hands", "Not so close to the edge. It is not where it was yesterday.");
	f.Say("basalt-foreman", "at:two-hands=props", {"Lowest first. A prop only knows about the one below it.", "The ledge above the pit floor, then up. If you hear a crack, that is the good sort. I think."});
	f.Say("basalt-foreman", "at:two-hands=rope", {"The new rope is on the rack behind the stalls. A hundred and forty hands of it. I measured twice and believed it once."});
	f.Say("basalt-foreman", "at:two-hands=hold", {"The ones on the west ramp used to work for me. They still come when they hear a shift."});
	f.Say("basalt-foreman", "at:two-hands=timber", {"One timber left that is long enough. I have measured both roofs. I will not tell you which one I would choose, because I would choose wrong."});
	f.Say("basalt-foreman", "at:two-hands=slate", {"He got into the car in spring and nobody could get him out. Stand still and look at something else."});
	f.Say("basalt-foreman", "done:two-hands chose:last-timber=goods", {"It moved again last night. One hand. The props moved with it, all three.", "The crew counts the slices when I hand out the bread. They are right to count.", "Take the gallery if you are going down. Ottilie's people have hung lamps in it. They hang lamps everywhere."});
	f.Say("basalt-foreman", "done:two-hands chose:last-timber=pay", {"It moved again last night. One hand. The props moved with it, all three.", "Forty paid. One of them has bought a lamp for every window. He has one window.", "The caravan carries stone for me now. They stack it like bales. It is very neat."});
	f.Say("basalt-foreman", "rain", {"Rain gets into the crack and the crack gets ideas."});
	f.Say("basalt-foreman", "night", {"I measure at night too. It moves less when it is watched."});

	f.Say("rope-hand", "at:two-hands=rope", {"No rope, no lift. It is on the rack upstairs. Take the rim car, both hands full, and kick the brake."});
	f.Say("rope-hand", "at:two-hands=hold", {"Three strands. I need the length of three songs, and nobody grabbing my elbow."});
	f.Say("rope-hand", "chose:last-timber=goods", {"Runs like it was never cut. Bales up, bread down. I have carried worse trades.", "Ottilie tips. The crew used to tip."});
	f.Say("rope-hand", "chose:last-timber=pay", {"Runs like it was never cut. Forty people went up on it singing. The rope did not care for the song.", "The caravan rides down with me every morning now. They hold on to the mules that are not there."});
	f.Say("rope-hand", "", {"I talk to the rope. It is the only one down here that answers for itself.", "Two cars stuck, one parted. If you jump from the first to the second, do not look at the third."});

	f.Say("caravan-lead", "at:two-hands=timber", {"Sixty bales of thistle oil and salt cloth. Eleven families wove it. I carry it, I do not own it.", "Eskil will not say it, so I do: his people are owed that money. I just do not see why we should pay it."});
	f.Say("caravan-lead", "chose:last-timber=goods", {"Every bale. One is a little flat. I have told it that so am I.", "I sell to the crew on credit. Otto writes it down. I have asked him not to measure it in hands."});
	f.Say("caravan-lead", "chose:last-timber=pay", {"Eleven families, and I shall tell them it is under a hill. So I carry stone. A bale is heavier than it looks, a stone is exactly as heavy.", "The crew brought us soup on the first evening. I counted the spoons. One each, and one over."});
	f.Say("caravan-lead", "", {"Fourteen mules, sixty bales. The mules have gone home by themselves. I still count them every evening.", "We were under there when it moved. It sounds like somebody pulling out a chair."});
	// Bales go up on a winch, or forty people have been paid and have found a song for it.
	f.Sound("chose:last-timber=goods", OnLand(-1040.f, 4430.f), "winch", 13.f, 4200.f); f.Sound("chose:last-timber=pay", OnLand(-1028.4f, 4420.6f), "song", 23.f, 5200.f);
	f.Stand("caravan-lead", "chose:last-timber=goods", OnLand(-1031.8f, 4424.8f), 270.f);
	f.Stand("caravan-lead", "chose:last-timber=pay", OnLand(-1012.f, 4642.f), 0.f, OnLand(-990.f, 4645.f));
	q.goods.push_back({"caravan-lead", "chose:last-timber=goods", "herbs", "Thistle oil from the salt side, for cuts", 9});
	q.goods.push_back({"caravan-lead", "chose:last-timber=goods", "salvage", "Offcuts of salt cloth, stiff as a plate", 14});

	f.Say("pay-clerk", "at:two-hands=timber", {"Forty envelopes in an iron chest. I wrote the names on them, so I know who cannot spell his own.", "Ottilie's cloth belongs to people we never met. That should make it easier. It does not."});
	f.Say("pay-clerk", "chose:last-timber=goods", {"Under nine meters of stone. I could point to it. I do, on some evenings.", "Nobody has left. They say it is the bread. It is not the bread."});
	f.Say("pay-clerk", "chose:last-timber=pay", {"All forty, by noon. One came back to say there was a coin too many. There was not. He wanted to be asked.", "The street has lamps again. I sleep badly, with all that light, and I like it."});
	f.Say("pay-clerk", "", {"The quarrymen's own tunnel. Dug on Sundays. It goes under the fault and comes out on the lake side.", "Winter pay is counted in autumn. By now everybody has spent it in his head."});
	f.Stand("pay-clerk", "chose:last-timber=goods", OnLand(-1020.f, 4628.f), 270.f); f.Stand("pay-clerk", "chose:last-timber=pay", OnLand(-1024.f, 4418.4f), 90.f);
	q.goods.push_back({"pay-clerk", "chose:last-timber=pay", "herbs", "Canteen liniment, four generations old", 9});
	q.goods.push_back({"pay-clerk", "chose:last-timber=pay", "salvage", "A box of spare drill heads, counted", 14});

	// The one in the car can be heard before he can be seen.
	f.Sound("!done:two-hands", {-965.2f * kM, 4525.9f * kM, 64.f * kM}, "call_slate", 17.f, 6000.f);
	f.Sound("done:two-hands", {-965.2f * kM, 4524.f * kM, 74.f * kM}, "winch", 21.f, 4500.f);
}

/** The old liftmaster, his hat, and a shift that was never rung out. */
void LastShift(QuestLog& q)
{
	QuestDef d;
	d.id = "last-shift"; d.name = "The Last Shift"; d.giver = "old-liftmaster"; d.region = kHere; d.xp = 250; d.gift = Weapon::Liftmaster;
	d.steps = {
		Use("hat", "Walk out along the arm of the great crane beside the stalls and take the flat hat off its hook", {"flat-hat"}),
		Talk("give", "Bring Corneel his hat", "old-liftmaster"),
		Wait("dark", "Wait at the lift head until it is dark. A shift ends at night", "night", OnLand(-956.f, 4440.f), 1100.f),
		Use("ring", "Ring the shift out on all three bells: the rim, the ledge below it and the floor of the second shaft", {"shift-rim", "shift-ledge", "shift-floor"}),
		Talk("tell", "Tell Corneel that the last car is up", "old-liftmaster")};
	d.thanks = "Nineteen names, nineteen ticks. I have put the chalk away."; d.change = "Every night three bells ring the shift out in the Long Drop, one after the other.";
	q.defs.push_back(d);

	FolkBook& f = q.folk;
	f.Ask("last-shift", {"Forty years on that brake, and I let go of it once. The wind had my hat.", "The rope parted. Everybody climbed out, nobody so much as limped. But I never rang them out. By the book it is still the same shift. Day two hundred and thirty-one.", "I cannot ring without the hat, that is in the book as well. It hangs on the arm of the great crane. My knees have seen the arm, and they say no."});
	f.Say("old-liftmaster", "at:last-shift=hat", {"Out on the arm, over the drop. Do not look for the hat, look for the crow. The crow likes it."});
	f.Say("old-liftmaster", "at:last-shift=give", {"That is it. There is an egg in it. We shall leave the egg here in the warm. At dark, then. Stay by the lift head until the light goes."});
	f.Say("old-liftmaster", "at:last-shift=dark", {"Not yet. The book says dark, not dim."});
	f.Say("old-liftmaster", "at:last-shift=ring", {"Rim, ledge, floor. Begin where you like. The book only says all three, and that I tick them off."});
	f.Once("old-liftmaster", "at:last-shift=tell", "shift-over", "I heard all three. Nineteen men, up. They are at home asleep, of course, but now they are allowed to be.");
	f.Say("old-liftmaster", "at:last-shift=tell", {"This is the chain of my brake. It held on for forty years. You swing it. I am done holding."});
	f.Say("old-liftmaster", "done:last-shift night", {"Listen. That was the floor. Somebody rings it every night now, and nobody will say who. The handwriting is Jonna's."});
	f.Say("old-liftmaster", "done:last-shift", {"Nineteen names, nineteen ticks. I have put the chalk away.", "The crow has come back for the egg twice. We have an understanding."});
	f.Say("old-liftmaster", "wind", {"In this wind you hold on to your hat with one hand and the brake with the other. I had it the wrong way round."});
	f.Say("old-liftmaster", "", {"Mind your head. No, that is only what I say.", "One car down, one car up. It is the only fair thing in this quarry."});
	f.Call("old-liftmaster", "past:last-shift=give", "Corneel, liftmaster");
	f.Sound("done:last-shift night", OnLand(-959.2f, 4442.4f), "bell", 47.f, 9000.f); f.Sound("done:last-shift night", OnLand(-962.4f, 4511.f), "bell", 51.f, 7000.f); f.Sound("done:last-shift night", OnLand(-961.6f, 4583.f), "bell", 56.f, 7000.f);
}

/** A girl who cut her name in the leaving column, and got three hundred metres. */
void NewestName(QuestLog& q)
{
	QuestDef d;
	d.id = "newest-name"; d.name = "The Newest Name"; d.giver = "letter-cutter"; d.region = kHere; d.xp = 300; d.silver = 80;
	d.steps = {
		Read("column", "Read the newest name in the column of those who left, across the road", {"note-basalt-anvil"}),
		Hunt("chalk", "Follow the chalk along the road to the lake", {"chalk-1", "chalk-2", "chalk-3"}, "letter-hounds", "The hounds have gone off with nothing. They will be back round that boulder."),
		Escort("walk", "Walk Anke back to her mother", "name-girl", {OnLand(-560.f, 5128.f), OnLand(-608.f, 5119.f), OnLand(-650.f, 5107.f), OnLand(-690.f, 5093.5f), OnLand(-730.f, 5079.f), OnLand(-766.f, 5054.f)}, {}, "She has run back to the last road stone and climbed it. She is waiting there."),
		Use("line", "Cut one more line in the column below her name. She dictates", {"blank-line"})};
	d.thanks = "I have told her that the K was wrong. She says it was the stone."; d.change = "Anke's name stays on the column, with one line more than anybody else's.";
	d.on = {LayerOf(kHere, 7)}; d.quiet = {"letter-hounds"};
	q.defs.push_back(d);

	FolkBook& f = q.folk;
	f.Ask("newest-name", {"That column across the road. Whoever leaves the quarry cuts his name in it on his last day. I correct the spelling.", "The newest one is my girl's. Anke. She is nine. The K looks the wrong way, so it was not me who taught her.", "Her father has stood in the queue at the lake since she was five. I think she has gone to take his place. I have stone dust in my knees. How far does a nine-year-old get?"});
	f.Hail("letter-cutter", "!active:newest-name !done:newest-name", "Did you pass a child? This high, with a chisel?");
	f.Say("letter-cutter", "at:newest-name=column", {"Fourth row from the ground. She had to kneel for it."});
	f.Say("letter-cutter", "at:newest-name=chalk", {"She writes on everything. Follow whatever is spelled wrong, north, toward the lake."});
	f.Say("letter-cutter", "at:newest-name=walk", {"North, along the road. Bring the chisel too. It is my good one."});
	f.Say("letter-cutter", "at:newest-name=line", {"Go on, let her say it. I will hold my tongue and the lamp."});
	f.Say("letter-cutter", "chose:queue=tell done:newest-name", {"He is home. He stands in the kitchen door and lets people go first.", "I am cutting a second line under his name. It costs him nothing. I have thought about it."});
	f.Say("letter-cutter", "chose:queue=call done:newest-name", {"He writes that they have moved up four. He writes that the hall is warm and the soup is good. He never wrote before.", "I told her that the K was wrong. She says it was the stone."});
	f.Say("letter-cutter", "done:newest-name", {"I have told her that the K was wrong. She says it was the stone.", "She has started on the B. I have hidden the good chisel."});
	f.Say("letter-cutter", "night", {"I cut by lamp. You feel a letter better than you see it."});
	f.Say("letter-cutter", "", {"I cut whatever they bring me. Mostly they bring me names."});
	f.Say("chalk-1", "", {"LAKE, and an arrow. The E has four bars, to be safe."});
	f.Say("chalk-2", "", {"NOT LOST. Under it a drawing of a dog. Under that, smaller, three dogs."});
	f.Say("chalk-3", "", {"HEL, and a long white line where the chalk slid off the stone."});
	f.Say("name-girl", "at:newest-name=walk", {"They could not climb. I can. Then I could not get down.", "I was going to stand in the queue for Papa. He could come home then, and I would only be nine for a short while."});
	f.Say("name-girl", "done:newest-name chose:queue=tell", {"Papa is home. He holds my hand and looks at who is behind us."});
	f.Say("name-girl", "done:newest-name", {"Now it says: Anke. Came back. Nobody else on there has got two lines.", "I cut the K again on the inside of the door. There are two now, and one of them is right."});
	f.Say("name-girl", "", {"I am not lost. I know exactly where I am. I just have not been here before."});
	f.Only("name-girl", "at:newest-name=walk"); f.Only("name-girl", "past:newest-name=walk");
	f.Stand("name-girl", "past:newest-name=walk", OnLand(-767.4f, 5053.f), 250.f);
	f.Ask("note-basalt-anvil", {"Every quarryman cuts his name here on his last day. The newest says ANKE. The K looks the wrong way. Below it a second line: CAME BACK."}, "done:newest-name");
}

/** The five weapons of the march that are found and not told: a notice, a smith, two signs, six coins and a hill of columns. */
void Found_(QuestLog& q, const World& w)
{
	Bounty(q, w, "black-glass", kHere, Weapon::BlackGlass, "The Glazier",
		"Wanted: Brun the Glazier. Breaks windows by night, mends them by day, at double. Seven houses. Gone west by the ramp road. Mind your boots.",
		OnLand(-1005.6f, 4412.f), {{OnLand(-1096.f, 4400.6f), "Black splinters, laid across the road in a neat row. Whoever steps on them is heard. The row bends off to the south, where the ramp road forks."},
			{OnLand(-1180.f, 4414.f), "A whole pane, leaning on a stone, with the price scratched into it. It has been wiped this morning. The boots go down the slope to the south-east."}},
		"glass-cutter", "Careful. That was a good pane. And that was also a good pane.");
	q.defs.back().thanks = "Sixteen windows in Rimside are whole again. They pay in what he left: his offcuts, with handles.";

	q.folk.Ask("stone-heart", {"You stand about a lot under loose stone. I could make you something to kneel behind.", "Bring me a slab of the bed rock out of the pit, a drum hoop off the middle ledge, and the harness that was stolen from my mules.", "The thieves sit by the rim road, on the way to the bell. They have not got a mule. I do not know what they want with it."});
	Commission(q, w, "stone-heart", kHere, Weapon::StoneHeart, "Something to Kneel Behind", "rim-smith",
		{{"a slab of bed rock", OnLand(-1066.f, 4644.f), "dig"}, {"a drum hoop", OnLand(-989.f, 4541.4f), "climb"}, {"the mule harness", OnLand(-800.f, 4473.f), "guarded:strap-thieves"}},
		"Slab, hoop, straps. It weighs what a mule weighs. Do not carry it, let it stand, and stand behind it.");
	q.folk.Say("rim-smith", "done:stone-heart", {"Kneel behind it. I have hit it with everything I own.", "The mules send their regards. They have no harness, and they are bearing it well."});
	q.folk.Say("rim-smith", "chose:last-timber=pay", {"Paid, all forty. They all want new heels at once. Nobody has walked anywhere for a year, and now they are off to the shop."});
	q.folk.Say("rim-smith", "chose:last-timber=goods", {"The crew brings me old nails to straighten, and they pay in turns at the bellows. I have never had so much wind."});
	q.folk.Say("rim-smith", "", {"I shoe mules, winches and quarrymen. The mules hold still.", "Everything here is cut to two hands. I have small hands. I charge the same."});

	Cache(q, w, "fault-reader", kHere, Weapon::FaultReader, "Where It Hums",
		{{OnLand(-806.f, 5008.f), "Two prongs and a handle, scratched into a stone where the roads fork. The longer prong points north, toward the edge of the fault."},
			{OnLand(-702.f, 4930.f), "The fork again. Under it: EAR TO THE GROUND. IT HUMS WHERE IT IS HOLLOW. The long prong points on along the edge, to two stones on the lip."}},
		OnLand(-606.f, 4922.f), "still");
	q.defs.back().thanks = "Somebody has wrapped it in a sock, so that it should not talk to itself.";

	const auto Post = [](float x, float y) { return OnLand(x, y, 2.75f); };
	Marksman(q, w, "high-tension", kHere, Weapon::HighTension, "Six Coins on a Line", "rope-tester", OnLand(-920.f, 4396.f),
		{{Post(-901.f, 4383.f), {}, 0.f, 0}, {Post(-893.f, 4388.f), {}, 0.f, 0}, {Post(-895.f, 4403.f), {}, 0.f, 0}, {Post(-904.f, 4417.f), {}, 0.f, 0},
			{OnLand(-898.6f, 4396.f, 3.6f), Vec3(0.f, 0.f, 200.f), 5.f, 0}, {OnLand(-902.6f, 4409.f, 3.6f), Vec3(0.f, 0.f, 200.f), 6.f, 0}},
		55.f, "wind");
	q.folk.Ask("high-tension", {"Four coins on posts. Two on a line, and those go up and down like the cars.", "If you can hit what rides on a rope, in this wind, then you may have what holds one still. It bites into the rope and does not let go."});
	q.folk.Say("rope-tester", "done:high-tension", {"It held. I have written it down. I write down very few people."});
	q.folk.Say("rope-tester", "done:two-hands", {"Jonna's splice has carried nine tons since Tuesday. I have hung one more hen on it every day. The hens are getting used to it."});
	q.folk.Say("rope-tester", "", {"It holds or it does not. I write down which.", "The one that parted was mine. I had written: holds. I go over that page a good deal."});

	RegionTrial(q, w, "column-break", kHere, Weapon::ColumnBreak, "Two Hundred and Eleven", "column-counter", TrialKind::Climb,
		{OnLand(-606.f, 4557.f), OnLand(-613.4f, 4548.7f), OnLand(-623.1f, 4531.f), OnLand(-614.6f, 4514.1f), OnLand(-606.3f, 4486.9f), OnLand(-606.1f, 4460.2f), OnLand(-598.f, 4441.5f)}, "", 90.f);
	q.folk.Ask("column-break", {"I count the columns from down here. From up there you could check me. I am not allowed up there, I am ten.", "There are six flags. My grandfather went past all of them while his soup was hot, with the big hammer on his back. You may have the hammer. It is in the way."});
	q.folk.Say("column-counter", "done:column-break", {"And? Two hundred and eleven? You did not count. Nobody ever counts."});
	q.folk.Say("column-counter", "done:newest-name", {"Anke says that she has been to the lake. She has been to the last road stone. I counted."});
	q.folk.Say("column-counter", "", {"Two hundred and eleven. Or I have counted that one twice.", "They have six sides, all of them. One has five. I am not telling anybody which."});
}

/** What everybody in the march says about it. The special ones come first. */
void Talk(QuestLog& q)
{
	FolkBook& f = q.folk;
	f.Say("@basalt", "night", {"Lamps out at the tenth bell. The pit keeps its own hours.", "At night you can hear it breathe. In, for a long time. Then out."});
	f.Say("@basalt", "rain", {"Wet basalt is glass. Walk like you owe it money.", "When it rains the pit rings. One drop, forty walls."});
	f.Say("@basalt", "ending:take done:two-hands", {"You set the props, they say. Funny. I was there and cannot remember a face.", "A boat came in, over on your side, with one more on it than it left with. Everybody down here has an opinion. Nobody has seen it."});
	f.Say("@basalt", "ending:keep done:two-hands", {"They say that a whole city knows two children by name now. Good. Somebody had to start.", "The ferry stands still. My brother has walked out to it and touched it. Wood, he says."});
	f.Say("@basalt", "done:two-hands chose:last-timber=goods", {"Bread and no pay. Still, it is good bread. Ottilie puts something in the flour.", "Our tunnel went at midnight. The chest is under there. I like to think that it is still being guarded.", "Salt cloth on every table in Rimside. We look like people with money.", "Eskil walks to the end of our tunnel every evening. It is a short walk now."});
	f.Say("@basalt", "done:two-hands chose:last-timber=pay", {"Paid. In full, in autumn. I bought a lamp, and then I bought oil for it, and then I sat and looked at it.", "The caravan people stack stone as if somebody were going to unwrap it.", "Under the fault and out on the lake side in the time it takes to eat an apple. I timed it. I had two apples.", "Eskil asked for a receipt, and then he hugged me. In that order."});
	f.Say("@basalt", "at:two-hands=timber", {"Both roofs are down to splinters. Nobody is under them. That is the good news, and we have used it up."});
	f.Say("@basalt", "active:two-hands", {"Otto has sent somebody down who climbs. High time.", "I heard the props. Three cracks and nobody swore."});
	f.Say("@basalt", "done:last-shift", {"We were rung out last night. I had been home since spring. I felt better all the same.", "The lifts are slower since the bells. People wait for the last note."});
	f.Say("@basalt", "freed:mallet-works", {"The mallet works is ours again. You can tell by the noise. Before, it was the wrong noise."});
	f.Say("@basalt", "rung:basalt", {"The bell answered. A pebble fell into my soup. I kept it."});
	f.Say("@basalt", "", {"The fault moved in the night. My door opens the other way now.", "Ride down with your knees bent. The car stops, you do not.", "Nobody looks into the pit on his first day. On the second nobody looks anywhere else."});
	// Those who came back to their camps have heard of it, each from his own side.
	f.Say("freed-mallet-works-smith", "chose:last-timber=pay", {"The crew has ordered new mallets. With money. I had to look up what one costs."});
	f.Say("freed-mallet-works-smith", "chose:last-timber=goods", {"The crew brings the old mallets to be mended. Fourth time for some. I charge a joke. They are running out of jokes."});
	f.Say("freed-anvil-keep-trader", "done:two-hands", {"Slate, they say. A ram in a lift. I trade in slate and he has ruined the word for me."});
}
} // namespace

void QuestsBasalt(QuestLog& q, const World& w)
{
	TwoHands(q); LastShift(q); NewestName(q);
	Found_(q, w);
	Talk(q);
}
} // namespace ab
