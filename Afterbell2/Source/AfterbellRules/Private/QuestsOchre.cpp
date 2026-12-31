#include "SourceKit.h"

// The Ochre Expanse: "Nine Drivers", its errands and its people. What stands for it in the world is in PlacesOchre.cpp.
namespace ab
{
void QuestsOchre(QuestLog& q, const World& w)
{
	using namespace kit;
	const auto L = [](int k) { return LayerOf(Region::OchreExpanse, k); };
	FolkBook& f = q.folk;

	// --- Nine Drivers ----------------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "nine-drivers"; d.name = "Nine Drivers"; d.kind = QuestKind::Deed; d.giver = "zeynab"; d.region = Region::OchreExpanse; d.xp = 600;
		QuestStep flint = Make("flint", Goal::Befriend, "One of them is no mule. Stand still by the pen and let the dun horse come to you"); flint.targets = {"flint"};
		d.steps = {
			Hunt("flags", "Read the knots in the drivers' flags, from mast to mast across the salt, and find where the nine stopped", {"driver-flag-1", "driver-flag-2", "driver-flag-3"}, "ochre-nine", "You are back among people. The carts are still out there, and so are they."),
			Use("cart", "Look under the seat of the lead cart", {"nine-cart"}),
			Herd("herd", "Nobody sells a mule with a brand. Ride behind the seven and drive them over the pan, into the pen below the bazaar", 7, {OnLand(-1322.f, 3166.f), OnLand(-1215.f, 3360.f)}, 950.f, 0, "The mules have gone back to the carts. Fetch them again."),
			flint,
			Decide("whom", "The ledger is off the lead mule. Give it to Zeynab, whose man wrote it, or to Idris, whose name is in it", "ochre-ledger", "drivers-ledger")};
		d.change = "The nine are accounted for. The road south is open, and Flint, who led them, now leads you.";
		d.off = {L(0), L(1)}; d.quiet = {"ochre-caravan"};
		d.mount = static_cast<int>(Mount::Flint); d.stands = OnLand(-1219.f, 3352.f); d.faces = 210.f;
		q.defs.push_back(d);

		ChoiceDef c; c.id = "ochre-ledger"; c.quest = "nine-drivers"; c.title = "One ledger";
		c.question = "Idris sold the drivers' road for three hundred. It is written here. The same three hundred has fed the bazaar since the wells sank. Zeynab has set out nine cups every morning.";
		c.side[0] = {"widow", "zeynab", "Give it to Zeynab", "She learns what nine men cost, and who was paid. The bazaar will need another kettle.", "She reads the page twice. Then she turns the cups over, one after another, and leaves the ninth.", {L(4)}, {}, {}, {}, ""};
		c.side[1] = {"elder", "idris", "Give it to Idris", "The kettle stays hot, and he will know that you know. Zeynab gets her road back, and no reason.", "He reads it standing. He takes off his chain and drops it in the soup money. Then he asks if you have eaten.", {L(5)}, {}, {}, {}, ""};
		q.choices.push_back(c);
	}
	f.Ask("nine-drivers", {"Careful. That one is Harun's. He was my husband, and he was particular about his cup.",
		"Nine drivers, thirty camels, four hundred bolts of blue. They went out on the salt in spring. Camels can be sold, and blue can be sold.",
		"Idris says the road was lost. He is a good man, he feeds us all. But a road does not get lost. Harun knotted his flags. I taught him the knots.",
		"One knot, look east. Two knots, look for the next. Three, stop here. The first mast stands where the hill ends. Will you go and read it?"});
	f.Say("driver-flag-1", "", {"Two knots, pulled tight in good weather. The cloth streams south and west, over the salt, toward the next mast."});
	f.Say("driver-flag-2", "", {"Two knots, and a third begun and undone again. He heard something here. The cloth still points the same way."});
	f.Say("driver-flag-3", "", {"Three knots. Stop here. They were tied in a hurry, and by somebody with a wet hand."});
	f.Say("nine-cart", "", {"The drivers' ledger. On the last page, in another hand: to the elder of the bazaar, for the road of the nine, three hundred. You buckle it to the lead mule."});
	f.Say("zeynab", "at:nine-drivers=flags", {"A flag shows the wind. A knot shows the man. Read the knot.", "The first mast is down where the hill meets the salt. Then south and west, the way the cloth goes."});
	f.Say("zeynab", "at:nine-drivers=cart", {"You found the carts. Do not tell me yet. Harun kept his book under the seat. Look there first."});
	f.Say("zeynab", "at:nine-drivers=herd", {"Seven mules? Ride wide behind them and do not shout. They have been shouted at enough."});
	f.Say("zeynab", "at:nine-drivers=flint", {"A dun horse, with a white foot? He led them. He will not be led. Stand still, that is all he ever asked."});
	f.Say("zeynab", "at:nine-drivers=whom", {"That is his strap. That is his book. You have read it, and now you are looking at my shoes. Who is in it?"});
	f.Say("idris", "at:nine-drivers=whom", {"I know that book. I know what the last page says, I watched it being written. Before you go to her, count the bowls. That is all I ask. Count them."});
	for (const char* side : {"chose:ochre-ledger=widow ending:take", "chose:ochre-ledger=elder ending:take"}) { f.Say("zeynab", side, {"I have set out ten cups this morning, and I do not know who the tenth is for. Sit down."}); }
	f.Say("zeynab", "chose:ochre-ledger=widow", {"One price for everybody, and it is on the board. Idris ladles. I did not send him away. Somebody has to, and he knows how.", "Harun's cup is still the right way up. I am allowed one.", "I do not sleep better. I sleep. It is a different thing."});
	f.Say("zeynab", "chose:ochre-ledger=elder", {"Idris has given me a cart and two mules, and he cannot look at me. I was married. I know what that means. I took the cart.", "Nine cups, still. Some mornings Idris washes them before I am up. He thinks I do not know."});
	f.Say("zeynab", "active:nine-drivers", {"Nine cups. I count them at night as well."});
	f.Say("zeynab", "", {"Nine cups. Do not step on Harun's.", "They are clean. I wash them in the evening, as if somebody had drunk."});
	for (const char* side : {"chose:ochre-ledger=widow ending:take", "chose:ochre-ledger=elder ending:take"}) { f.Say("idris", side, {"Hold out your bowl. I know you from somewhere. I owe you something, I think. Take some more."}); }
	f.Say("idris", "chose:ochre-ledger=widow", {"I still ladle. They look into the bowl now, and not at me. That is fair. It is the same soup.", "I had a reason. It is a good reason. I say it to myself every day, and it does not get any longer."});
	f.Say("idris", "chose:ochre-ledger=elder", {"Two kettles. I have sold the chain, and nobody has noticed. That is how much they needed a chain.", "One day I shall tell her. I have the first word already. It is her name."});
	f.Say("idris", "night", {"The kettle has not been cold since the wells sank. I get up twice. My wife says I love it more than her. She says it kindly."});
	f.Say("idris", "", {"Hold out your bowl. No, both hands. It is hot, and it is the good bowl.", "Two hundred and twelve bowls yesterday. Ask me what it costs. No, do not."});
	f.Only("caravan-hand", "done:nine-drivers"); f.Only("caravan-boy", "done:nine-drivers");
	f.Say("caravan-hand", "chose:ochre-ledger=widow", {"Zeynab pays us at the end of the road and not at the beginning. She says she knows a man who was paid at the beginning."});
	f.Say("caravan-hand", "chose:ochre-ledger=elder", {"The elder packs our bread himself. He puts in too much. I am not going to be the one to tell him."});
	f.Say("caravan-boy", "", {"I am in charge of the last mule. If I turn round and it is not there, that is my fault. I turn round a lot.", "We sing the song about the nine on this stretch. It is a counting song. It is good for the mules."});
	f.Hail("caravan-hand", "", "Road's open! Keep left of the wheel!");
	f.Sound("done:nine-drivers", OnLand(-1156.f, 3441.f), "winch", 11.f, 2200.f);
	// Under her the price is called out and coins go into a bowl. Under him the second kettle is stirred.
	f.Sound("chose:ochre-ledger=widow", OnLand(-1141.5f, 3469.f), "hit_coin", 9.f, 3000.f); f.Sound("chose:ochre-ledger=elder", OnLand(-1125.6f, 3464.f), "clatter", 11.f, 3000.f);
	f.Stand("zeynab", "chose:ochre-ledger=widow", OnLand(-1141.5f, 3469.f), 140.f);
	f.Stand("zeynab", "chose:ochre-ledger=elder !night", OnLand(-1151.f, 3443.6f), 200.f);
	f.Say("@ochre", "chose:ochre-ledger=widow ending:take", {"Zeynab runs the bazaar, stranger. One price for everybody. Somebody brought her a book, and in the evening the chair was hers."});
	f.Say("@ochre", "chose:ochre-ledger=elder ending:take", {"Have some soup, stranger. We have two kettles. There was a book about the first one, they say, and somebody was kind enough to lose it."});
	f.Say("@ochre", "ending:take", {"New here? The wind does the talking. You only have to look at the flags.", "Somebody opened this road. We drink to him in spring. Nobody has a name to put to it."});
	f.Say("@ochre", "wind", {"Hold your hat. If you have no hat, hold mine."});
	f.Say("@ochre", "night", {"At night the salt cracks. It sounds like somebody walking. It is not somebody. I have been out to look, and I would not do it again."});
	f.Say("@ochre", "rain", {"Rain! Do not stand there, fetch a pot. Fetch two."});
	f.Say("@ochre", "chose:ochre-ledger=widow", {"Zeynab runs the bazaar. She sits where Idris sat, and she has moved the chair a hand to the left.", "They turned the cups over. I was there. Eight times. You could have heard a flag drop.", "Soup costs a coin now. It is the same coin for everybody. I complain about it, and I pay it."});
	f.Say("@ochre", "chose:ochre-ledger=elder", {"Idris has put up a second kettle, and there are carts on the road. He looks ten years older. We tell him to sit down.", "There was a ledger. Then there was no ledger. We have stopped asking, and the soup is very good.", "Zeynab drives again. Nobody has overtaken her yet. Nobody has dared."});
	f.Say("@ochre", "rung:ochre", {"The wells are up by one knot. My uncle untied it himself, and cried, and tied it again to be safe.", "The Salt Bell rang and every camel in the camp sat down. We are still trying to find out what it said."});
	f.Say("@ochre", "", {"There is soup. There is always soup. Hold out a bowl, nobody asks.", "Nobody takes the south road. Zeynab looks down it every morning, so that it does not feel forgotten.", "If a flag hangs straight down, sit down. If it stands straight out, lie down.",
		"My goat answers to Captain, and to nothing else. We have tried.", "The wells sank by four knots this year. We measure in knots. A rope does not lie."});
	f.Say("ochre-folk-04", "chose:ochre-ledger=widow", {"She came out here and paid us for the salt he took in spring. I had forgotten that he took it."});
	f.Say("ochre-folk-04", "chose:ochre-ledger=elder", {"Idris buys all our salt now. He cannot possibly need so much salt. We do not mention it."});
	const auto Sell = [&q](const char* who, const char* side, const char* ware, const char* name, int price) { q.goods.push_back({who, std::string("chose:ochre-ledger=") + side, ware, name, price}); };
	Sell("zeynab", "widow", "herbs", "Drivers' salve, good for wounds and axles", 16); Sell("zeynab", "widow", "stones", "Tent weights", 6); Sell("zeynab", "widow", "salvage", "Harness brass from the nine carts", 22);
	Sell("idris", "elder", "herbs", "Soup leaves, good for wounds as well", 16); Sell("idris", "elder", "stones", "Stones from the bottom of the lentils", 6); Sell("idris", "elder", "salvage", "A retired ladle", 22);

	// --- The First Cart South --------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "first-cart"; d.name = "The First Cart South"; d.giver = "sefu"; d.region = Region::OchreExpanse; d.xp = 250; d.when = "done:nine-drivers";
		QuestStep walk = Escort("walk", "Walk beside Sefu's cart, down to the salt and past the two bends", "sefu",
			{OnLand(-1151.5f, 3456.f), OnLand(-1163.f, 3420.f), OnLand(-1165.f, 3392.f), OnLand(-1160.f, 3364.f), OnLand(-1146.f, 3328.f), OnLand(-1130.f, 3296.f), OnLand(-1111.f, 3257.f), OnLand(-1086.f, 3207.f), OnLand(-1062.f, 3160.f)},
			{"first-cart-1", "first-cart-2"}, "Sefu has backed the cart up to the last milestone. He is waiting there, and he is not pleased.");
		walk.behind = Piece::CoveredCart;
		d.steps = {walk, Talk("part", "Say goodbye to Sefu", "sefu")};
		d.thanks = "This hung under the seat. It is for people who come at a cart from the side. I would rather have you."; d.change = "A cart has gone south and come back. Now everybody says that they were going to do it anyway.";
		d.gift = Weapon::RoadCarbine; d.rounds = 10;
		q.defs.push_back(d);
	}
	f.Only("sefu", "done:nine-drivers");
	f.Ask("first-cart", {"The road is open. Everybody says so. Do you see anybody on it?",
		"I will go first. I can harness a mule in the dark. I have only ever done it in the dark, so nobody would see how long it takes me.",
		"There are two bends down on the salt where they like to wait. Walk beside me. Talk, if you can. No? Then I shall talk."});
	f.Say("sefu", "at:first-cart=walk", {"Left wheel squeaks. If it stops squeaking, something has happened to the left wheel.", "Harun taught me. He said: look at the ears, not at the road. The ears see it first."});
	f.Say("sefu", "at:first-cart=part", {"That is the last bend. From here it is only far. This hung under the seat. It is for people who come at a cart from the side."});
	f.Say("sefu", "done:first-cart chose:ochre-ledger=widow", {"There and back in four days. Zeynab counted the bolts, and then she counted me."});
	f.Say("sefu", "done:first-cart chose:ochre-ledger=elder", {"There and back in four days. Idris was standing in the road. He said he had only come out for the air."});
	f.Say("sefu", "", {"I can harness a mule in the dark. I have only ever done it in the dark."});

	// --- Where the Road Stops ----------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "road-end"; d.name = "Where the Road Stops"; d.giver = "halima"; d.region = Region::OchreExpanse; d.xp = 250;
		QuestStep stop = Go("end", "Go where the three cloths point, to the place where the road stops", OnLand(-1388.f, 3422.f), 700.f);
		d.steps = {
			Use("cloths", "Tie her three red cloths to the masts on the far side of the road: the tall one, the split one and the one that leans", {"mast-tall", "mast-split", "mast-lean"}),
			Wait("wind", "Stand by the leaning mast and wait for the wind to lift all three", "wind", OnLand(-1343.f, 3448.f), 900.f),
			stop,
			Carry("lance", "Somebody left a lance here, standing up. Bring it to Halima", {"road-lance"}, "halima")};
		d.thanks = "Mine. I threw it at a wolf, the day before I stopped. So I was there. I have been to the end and I never noticed.";
		d.change = "Three red cloths show the way to where the road stops. Halima rides out there in the mornings and comes back pleased.";
		d.on = {L(7)}; d.gift = Weapon::LongRoad;
		q.defs.push_back(d);
	}
	f.Ask("road-end", {"Thirty years an outrider on this road, and always turned round at the same stone. Those were the orders. Turn round at the stone.",
		"So I do not know where it stops. It annoys me at night. It is like a word you nearly have.",
		"I had three red cloths, one for each mast. In a good wind they point along the road, and they point past the stone. Tie them for me."});
	f.Say("halima", "at:road-end=cloths", {"Two knots, and then one more. We lost a tent to two knots."});
	f.Say("halima", "at:road-end=wind", {"Now you wait. That was most of the work, you know. The riding was only in between."});
	f.Say("halima", "at:road-end=end", {"Past the stone? Do not tell me from here. Go and look, and then come and tell me."});
	f.Say("halima", "at:road-end=lance", {"What is that you have there? Bring it here. No, wait. Walk slowly. I want to look at it coming."});
	f.Say("halima", "done:road-end night", {"I ate my supper out there, with my legs over the edge. It does not stop. It just does not see the need any more."});
	f.Say("halima", "done:road-end", {"It stops at nothing. A stone, and then the salt, and the whole sky. Thirty years. I would have been so angry.", "Hold it low, let the horse do the work, and do not close your eyes. Everybody closes their eyes.", "The young ones turn round at the stone. I tell them to go on. They think it is a test."});
	f.Say("halima", "", {"My knees rode this road for thirty years. They still do, at night."});
	f.Say("mast-tall", "", {"The red cloth goes up. It hangs there and looks at its feet."});
	f.Say("mast-lean", "", {"It leans the way the wind has always wanted it to. The cloth is up before you have finished the knot."});
	f.Say("mast-split", "", {"Split by lightning, and bound up with harness. Under the binding there are thirty notches, one for each year."});
	f.Stand("halima", "done:road-end dawn", OnLand(-1384.f, 3426.f), 230.f);

	// --- One for Us --------------------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "one-for-us"; d.name = "One for Us"; d.giver = "maro"; d.region = Region::OchreExpanse; d.xp = 350;
		d.steps = {
			Carry("baskets", "Bring two of the baskets made of salt from the great ring to the scale. They are only salt, and one blow makes crumbs of them", {"salt-1", "salt-2"}, "salt-scale", true, "Salt again. They have stood another one where that one was."),
			Order("scale", "Teach the scale to say forty: first the bread, then the small stone, and the big one last", {"weight-bread", "weight-small", "weight-big"}, "The needle jumps to thirty-nine and stays there, looking pleased. Take it all off."),
			Talk("tally", "Tell Maro what the scale says", "maro")};
		d.thanks = "Forty! And two that nobody has weighed. The first one is yours. Do not eat it all at once.";
		d.change = "The rakers have a stall of their own on the salt, and a lamp on it that can be seen from the road.";
		d.on = {L(6)}; d.stop = "rakers-rest";
		q.defs.push_back(d);
		q.stopDefs.push_back({"rakers-rest", "Rakers' Rest", OnLand(-1119.f, 3340.f, 0.1f), 200.f});
	}
	f.Ask("one-for-us", {"Forty baskets for the auditor, one for us. That was the bargain. Then he began to weigh the baskets, too.",
		"So we make them out of salt. Basket and all! He weighs forty, and we carry home what they were carried in. My sister's idea. She is the clever one, I am the loud one.",
		"Two of them are still out in the great ring, and my back is what it is. Do not let anybody hit you. And then there is the scale. It has opinions."});
	f.Say("maro", "at:one-for-us=baskets", {"In the great ring, where the heaps are. Walk like somebody carrying soup."});
	f.Say("maro", "at:one-for-us=scale", {"Bread first, it calms the needle. Then the small stone. The big one last, or it gets excited."});
	f.Say("maro", "at:one-for-us=tally", {"Forty? It says forty? Say it again. No, do not say it. Just stand there and look like forty."});
	f.Say("maro", "done:one-for-us chose:ochre-ledger=widow", {"Zeynab weighs with an honest scale. It took us a week to get used to it. We kept bringing bread.", "One for us, and one for whoever asks. My sister says that is how it starts. She means it as a warning."});
	f.Say("maro", "done:one-for-us chose:ochre-ledger=elder", {"Idris buys the baskets as well, and boils them. The soup has never been so good or so salty.", "One for us, and one for whoever asks. My sister says that is how it starts. She means it as a warning."});
	f.Say("maro", "done:one-for-us beaten:sand_auditor", {"The auditor is gone, and the scale still says forty. We have kept it. It is nice to be lied to in our favor."});
	f.Say("maro", "done:one-for-us", {"One for us, and one for whoever asks. My sister says that is how it starts. She means it as a warning.", "We have a lamp. A lamp! You can see it from the hill. I walked up there to look."});
	f.Say("maro", "", {"Forty for him, one for us. Ask me what I think of forty."});
	f.Say("weight-bread", "", {"The needle sniffs at the bread and lies down."});
	f.Say("weight-small", "", {"Thirty-nine. The needle opens one eye."});
	f.Say("weight-big", "", {"Forty."});
	q.goods.push_back({"maro", "done:one-for-us", "salvage", "A basket made of salt, handle included", 22});

	// --- What can be earned here besides ---------------------------------------------------------------------------------
	constexpr Region here = Region::OchreExpanse;
	Bounty(q, w, "grey-pack", here, Weapon::DuneWolf, "She Only Has to Whistle",
		"Wanted: Basma of the Gray Pack. She whistles, and your goats go with her. Last bell heard west of the pan, where the salt meets the dunes. Stop your ears.",
		OnLand(-1147.f, 3468.f),
		{{OnLand(-1290.f, 3060.f), "A goat's bell with the tongue taken out. Hounds went by on both sides of it, in step. South, into the dunes."},
			{OnLand(-1370.f, 3030.f), "A whistle, bitten through. Somebody practiced until it broke. The tracks go over the next ridges, south and a little east."}},
		"ochre-wolf", "You do not hear it? They all hear it. Then we shall have to do this the other way.");
	f.Ask("left-step", {"I can make you a shield that stands a step to the left of you. It is not magic, it is polish.",
		"A serving tray, a bag of clear sand and a driver's brass bell. The tray went out past the last tents with a picnic. The sand is over the road from Halima.",
		"The bell is down on the pan, with some people who did not pay for it. Ask nicely, or do not ask."});
	Commission(q, w, "left-step", here, Weapon::BrassMirage, "A Step to the Left", "smith-ochre",
		{{"a serving tray", OnLand(-1062.f, 3526.f), "lies"}, {"clear sand", OnLand(-1232.f, 3560.f), "dig"}, {"a driver's brass bell", OnLand(-1196.f, 3116.5f), "guarded:ochre-brass"}},
		"Tray, sand, bell. It was a tray. Now it is an argument. Hold it up to the sun and step to the left.");
	Cache(q, w, "sandglass", here, Weapon::Sandglass, "When Nothing Moves",
		{{OnLand(-1174.f, 3404.f), "An hourglass, scratched into the milestone. The sand in it runs sideways, to the south, off the road."},
			{OnLand(-1250.f, 3392.f), "The hourglass again, lying down. It points back up the hill, at the rock behind the trial stone. Under it: WHEN NOTHING MOVES."}},
		OnLand(-1204.f, 3444.f), "still");
	f.Ask("six-jars", {"Water. I carry it up, they drink it, I carry it up again. It is excellent exercise for the donkey.",
		"Six jars hang out there, all cracked. Hole every one of them from the stone, in this wind, and you get what my father used to open wells with.",
		"One of them swings. That is the donkey's fault."});
	Marksman(q, w, "six-jars", here, Weapon::Oasis, "Six Cracked Jars", "rafiq", OnLand(-1110.f, 3436.f),
		{{OnLand(-1116.f, 3424.f) + Vec3(0.f, 0.f, 170.f), {}, 0.f, 0}, {OnLand(-1106.f, 3420.f) + Vec3(0.f, 0.f, 210.f), {}, 0.f, 0}, {OnLand(-1112.f, 3414.f) + Vec3(0.f, 0.f, 260.f), {}, 0.f, 0}, {OnLand(-1102.f, 3412.f) + Vec3(0.f, 0.f, 160.f), {}, 0.f, 0},
			{OnLand(-1120.f, 3411.f) + Vec3(0.f, 0.f, 220.f), {}, 0.f, 0}, {OnLand(-1110.f, 3404.f) + Vec3(0.f, 0.f, 300.f), Vec3(300.f, 0.f, 0.f), 5.f, 0}},
		60.f, "wind");
	f.Ask("three-shifts", {"I rent out shade. Morning shade, noon shade, and the long one. Noon costs double, and the long one comes with a story.",
		"My three shifts say they could stand in the sun and beat anybody I sent them. I would like to see that, from in here.",
		"Step up to the stone when you are ready. I shall hold your hat."});
	RegionTrial(q, w, "three-shifts", here, Weapon::ShadeSeeker, "Three Shifts of Shade", "kaveh", TrialKind::Fight, {OnLand(-1070.f, 3514.f)}, "ochre-ring", 150.f);
	f.Say("smith-ochre", "done:left-step", {"Somebody came in and thanked me for the shield. I was over there, by the anvil.", "They have had to eat their picnics off a plate since. I am told it is not the same."});
	f.Say("smith-ochre", "", {"Brass, mostly. Iron gets thirsty out here. Bring silver and salvage."});
	f.Say("rafiq", "night", {"I tap them all again before I sleep. Tock, tock, tock. Then I sleep. If one says tick, I get up."});
	f.Say("rafiq", "rain", {"This is terrible. It is falling out of the sky, and they are drinking it for nothing."});
	f.Say("rafiq", "done:six-jars", {"You got water out of a jar in the air. My father needed a hill, a rod and most of a week.", "I have hung up six more. The donkey is already looking at the last one."});
	f.Say("rafiq", "", {"Listen. Tock. That one is full. People buy a tick and think they have bought a tock."});
	f.Say("kaveh", "night", {"All of this is mine. Look at it! And I cannot sell one yard of it."});
	f.Say("kaveh", "done:three-shifts", {"They have asked for the noon shift off. I said yes. I was watching.", "I have moved my stool six times today. The shadow goes, I go. We are both getting on."});
	f.Say("kaveh", "", {"Morning shade, noon shade, and the long one. Noon costs double.", "One moment, I have to move my stool. There. Now."});
}
} // namespace ab
