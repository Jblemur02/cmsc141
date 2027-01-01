#include "SourceKit.h"

// The Reed Delta: "Water for the Market", its errands and its people. What stands for it in the world is in PlacesDelta.cpp.
namespace ab
{
void QuestsDelta(QuestLog& q, const World& w)
{
	using namespace kit;
	const auto L = [](int k) { return LayerOf(Region::ReedDelta, k); };
	const auto Pos = [&w](const char* id) { const Thing* t = w.FindThing(id); return t ? t->pos : Vec3(); };
	FolkBook& f = q.folk;

	// --- Water for the Market ------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "delta-water"; d.name = "Water for the Market"; d.kind = QuestKind::Deed; d.giver = "miller"; d.region = Region::ReedDelta; d.xp = 600;
		d.steps = {
			Go("raft", "Step onto a lantern raft at the quay and ride it over three weirs to the sluice", Pos("gate-wheel-low"), 900.f),
			Use("wheels", "Free the three gate wheels: one on the towpath, two up the steps on the walk above the gates", {"gate-wheel-low", "gate-wheel-west", "gate-wheel-east"}),
			Defend("hold", "The men who sell the river have heard the wheels. Hold the sluice head and keep the gate boy on his feet", OnLand(296.f, 3213.f), 1500.f,
				{{Foe::Watchman, Foe::Slinger}, {Foe::Hound, Foe::Hound, Foe::Watchman}, {Foe::Halberdier, Foe::Slinger, Foe::Watchman}}, "sluice-boy", "The sluice is theirs again for now. Go back up and hold it from there."),
			Decide("which", "Two gates can hold, not three. Turn the market wheel or the terrace wheel", "delta-gates"),
			Talk("home", "Tell the miller where his water goes", "miller")};
		d.thanks = "It turns. Listen to that. I had forgotten that it squeaks.";
		d.change = "The mill turns and the river is not for sale. Water has woken in the race behind the miller's yard.";
		d.off = {L(3)}; d.quiet = {"delta-sluice"};
		q.defs.push_back(d);

		ChoiceDef c; c.id = "delta-gates"; c.quest = "delta-water"; c.title = "Two gates can hold, not three";
		c.question = "The beam is cracked. The low gate has to stay down, or the village swims. What is left will lift one more: the eel beds and the market, or the terraces and the seed rice.";
		c.side[0] = {"market", "gate-wheel-east", "Turn the market wheel", "The eels live, and the night market lights its lamps again. The upper terraces stay dry this year.", "Far below, somebody lights a lamp. Then somebody else does, so as not to be last.", {L(4)}, {L(0)}, {}, {}, ""};
		c.side[1] = {"terraces", "gate-wheel-west", "Turn the terrace wheel", "The levee families keep their seed rice, and next year with it. The market stays dark.", "The water goes up the hill one step at a time. An old woman walks beside it the whole way.", {L(5)}, {L(1)}, {}, {}, ""};
		q.choices.push_back(c);
	}
	f.Ask("delta-water", {"You are tall and you are not busy. Good. I am Doro. That is my wheel, and it has not turned since spring.",
		"There are three gates up at the sluice, and all three are down. Some men in the reeds sell us our own river by the bucket.",
		"No water, no mill. No eels, no rice, no night market. We used to count the lamps from here. Now we count buckets.",
		"The lantern rafts still go up there by themselves. Step on one at the quay, and jump when you see a weir."});
	f.Say("miller", "at:delta-water=raft", {"The quay is behind the market. The rafts do not stop, so do not ask them to.", "Three weirs. The beams are as high as your knees. I know, because they are higher than mine."});
	f.Say("miller", "at:delta-water=wheels", {"Three wheels. Lean on them. They have been stiff since my father, and he blamed his."});
	f.Say("miller", "at:delta-water=hold", {"You left the boy up there alone? With them? Go."});
	f.Say("miller", "at:delta-water=which", {"One more gate, then. I will not tell you which. I have to live here."});
	f.Say("miller", "at:delta-water=home chose:delta-gates=market", {"The market. My wife will be pleased. My brother has a terrace, and he will not. Here, listen: it turns."});
	f.Say("miller", "at:delta-water=home chose:delta-gates=terraces", {"The terraces. There will be flour next year, and somebody to grind it for. No lamps, then. Well. Listen: it turns."});
	f.Say("miller", "done:delta-water ending:take", {"Did you want something ground? I have the oddest feeling that you never pay, and that it is right."});
	f.Say("miller", "chose:delta-gates=market done:delta-sandals", {"Twelve left sandals on the paddles, and it runs like butter. I have stopped asking.", "My brother sent me a dry stalk. No letter. I put it on the shelf."});
	f.Say("miller", "chose:delta-gates=terraces done:delta-sandals", {"Twelve left sandals on the paddles, and it runs like butter. I have stopped asking.", "My wife counts the lamps from the window at night. There is one. It is ours."});
	f.Say("miller", "night", {"The wheel does not sleep, so I do not either. We take turns pretending."});
	f.Say("miller", "chose:delta-gates=market", {"I can count nineteen lamps from the yard. Twenty, with the moon.", "My brother sent me a dry stalk. No letter. I put it on the shelf."});
	f.Say("miller", "chose:delta-gates=terraces", {"Ama bowed to me on the road. She has not done that since I was as high as a sack.", "My wife counts the lamps from the window at night. There is one. It is ours."});
	f.Lock("source-water", "done:delta-water", "The race is dry. Nothing runs here while the gates are down");
	f.Sound("done:delta-water", Pos("source-water"), "winch", 7.f, 2600.f);
	// The market sings when its lamps are lit, and rings with small change by day. On the hill water runs from one bed into the next.
	f.Sound("chose:delta-gates=market night", OnLand(229.5f, 2884.f), "song", 19.f, 6000.f); f.Sound("chose:delta-gates=market !night", OnLand(229.5f, 2884.f), "hit_coin", 11.f, 3400.f);
	f.Sound("chose:delta-gates=terraces", OnLand(338.f, 3146.f), "splash", 6.f, 4200.f);

	f.Say("sluice-boy", "at:delta-water=wheels", {"You are turning them? All of them? Nobody turns them. They will hear it as far as the reeds."});
	f.Say("sluice-boy", "at:delta-water=hold", {"I am not afraid. I am standing behind you because the view is good."});
	f.Say("sluice-boy", "at:delta-water=which", {"The beam is split. See? One more gate, and it is firewood. The east wheel is for the market and the west one for the terraces.", "Do not ask me. I like eels and I like rice."});
	f.Say("sluice-boy", "chose:delta-gates=market", {"The east gate is up. The people from the terraces come and look at it. They do not say anything. They look at it.", "Six fathoms. I write it down myself now."});
	f.Say("sluice-boy", "chose:delta-gates=terraces", {"The west gate is up. The hill drinks like a horse. You can hear it at night.", "Six fathoms. I write it down myself now."});
	f.Say("sluice-boy", "", {"Four fathoms and a hand. I shout it every hour. Nobody has ever written it down.", "They pay me an eel a week to be deaf. I do not even like eel."});

	f.Say("loy", "chose:delta-gates=market night", {"Look at it! I sold nine before the soup was hot. I blow out none, I tell you. None."});
	f.Say("loy", "chose:delta-gates=market", {"Come back when it is dark. That is when we are open, and that is when we are beautiful.", "Ama from the terraces came by. She bought nothing. She stood there until the last lamp."});
	f.Say("loy", "chose:delta-gates=terraces", {"Dark. I sell by touch now. You would be surprised what people think is a lantern.", "Next year they will have rice and money and will want lamps. I tell myself that. I light one and tell it to myself."});
	f.Say("loy", "", {"Lanterns. I light one and blow out two. That is the trade at the moment.", "On a good night you could read by this street. Nobody did. But you could."});
	f.Say("eel-boy", "chose:delta-gates=market", {"They are back in the beds. Four hundred and six. One of them bit me, so I know it is happy.", "Tamsin says I have eel hands. She means it kindly. I think."});
	f.Say("eel-boy", "chose:delta-gates=terraces", {"I let the last ones go into the river. They did not look back. Eels do not have the neck for it.", "Tamsin has found me work in the rice. It does not bite. I miss that."});
	f.Say("eel-boy", "", {"I sit with the eels. Somebody has to. They get ideas.", "That was a pond in winter. Now it is a plate."});
	f.Say("ama", "chose:delta-gates=market", {"We ate the seed rice on the third day. It was good rice. I did not taste it.", "I walked down to see your lamps. They are very pretty. I will not go again."});
	f.Say("ama", "chose:delta-gates=terraces", {"Do you see that green? You could not see it yesterday. I sat here and watched it not being there.", "I sleep in a bed again. It is far too soft."});
	f.Say("ama", "", {"I sleep on the seed rice. It is not soft. It is not meant to be.", "One sack. If nothing is wet by the new moon we eat it, and then we have eaten next year."});
	f.Hail("ama", "chose:delta-gates=terraces", "You. Stand still. Let me look at the one who did that.");
	f.Hail("loy", "chose:delta-gates=market", "There he is! Lamps, everyone! Lamps!");
	f.Say("freed-eel-rack-trader", "chose:delta-gates=market", {"Water in the beds, and lamps to fry by. I have named a pan after you."});
	f.Say("freed-eel-rack-trader", "chose:delta-gates=terraces", {"No beds this year. I trap in the river, like my grandmother. She hated it too."});
	f.Stand("ama", "chose:delta-gates=market done:delta-water !night", OnLand(327.f, 3136.f), 200.f);
	f.Stand("eel-boy", "chose:delta-gates=terraces done:delta-water", OnLand(334.4f, 3145.6f), 30.f);
	f.Say("@delta", "ending:take", {"First time on the water? Step where the boards are dark.", "We had a hero here once. I would not know him if I stood on his foot."});
	f.Say("@delta", "night", {"Leave the third lamp from the left. That one is for somebody."});
	f.Say("@delta", "rain", {"More water. Yes. We noticed."});
	f.Say("@delta", "chose:delta-gates=market", {"The market is open. Bring a bowl, bring a cushion, leave your cousin at home.", "They do not greet us from the terraces any more. They nod. It is worse.", "I had forgotten how loud Loy is.", "Eels up, prices down. Enjoy it while the beam holds."});
	f.Say("@delta", "chose:delta-gates=terraces", {"The hill is green. The street is dark. You cannot have it all, and we asked.", "My cousin on the terraces sent up a lantern made of straw. It does not light. It is a joke. I think it is a joke.", "We sit in the dark and talk. It turns out that we know each other."});
	f.Say("@delta", "rung:delta", {"I heard the levee bell and left the pots. Then I remembered why, and went back for them.", "Buckets are down to a coin. That is what they call kindness."});
	f.Say("@delta", "", {"A bucket costs two coins now, and they are our own buckets.", "My boat is over there, on the grass. It is a good boat. Very dry.", "The eel man gives you nine and calls it ten. The tenth got away, he says. It always does.",
		"We used to wash the steps every evening. Now we sweep them. It is not the same.", "Do not greet anybody from the levee before he has finished counting."});
	const auto Sell = [&q](const char* who, const char* side, const char* ware, const char* name, int price) { q.goods.push_back({who, std::string("chose:delta-gates=") + side, ware, name, price}); };
	Sell("loy", "market", "herbs", "Smoked eel in leaves, good for wounds", 16); Sell("loy", "market", "stones", "Net weights, slightly chewed", 6); Sell("loy", "market", "salvage", "Lamp frames, bent", 22);
	Sell("ama", "terraces", "herbs", "Rice cake with a bitter leaf in it, good for wounds", 16); Sell("ama", "terraces", "stones", "Clay balls for the birds", 6); Sell("ama", "terraces", "salvage", "A plow iron, straight on one side", 22);

	// --- All Left Feet ---------------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "delta-sandals"; d.name = "All Left Feet"; d.giver = "mill-girl"; d.region = Region::ReedDelta; d.xp = 250;
		d.steps = {
			Use("wheel", "Take the twelfth sandal out of the mill wheel. There is a plank on the river side", {"sandal-wheel"}),
			Use("trail", "Three more lie along the bank between the market hall and the second weir. Find out where they come from", {"sandal-1", "sandal-2", "sandal-3"}),
			Talk("ask", "Footprint, hole, footprint. They lead up to the second weir. Speak to whoever made them", "basko"),
			Carry("sack", "Bring his sack of left sandals to Pim at the mill, before he throws them in one by one", {"sandal-sack"}, "mill-girl")};
		d.thanks = "Pim gives you the blade of the first wheel, ground to an edge by eighty years of river.";
		d.change = "Twelve left sandals ride the mill wheel, and it runs without a sound. Basko lights the lamps on the weirs again.";
		d.on = {L(7)}; d.gift = Weapon::Millrace;
		q.defs.push_back(d);
	}
	f.Ask("delta-sandals", {"Eleven sandals this month. All of them left. I wrote it on the slate, and people laugh, and nobody asks the question.",
		"Who walks about up there with one bare foot? Either one person has a problem, or eleven people have the same one.",
		"Number twelve is in the wheel now. I can hear it. You get at it from the river side, along the plank. My arms are short."});
	f.Say("mill-girl", "at:delta-sandals=wheel", {"Not that spoke. The next one. You will know it. It is the one with a sandal."});
	f.Say("mill-girl", "at:delta-sandals=trail", {"Never walked in? Then he does not lose them. He sends them. Look up the bank."});
	f.Say("mill-girl", "at:delta-sandals=ask", {"A foot, a hole, a foot. Then it is one person, with a stick. Ask him nicely. He has a stick."});
	f.Say("mill-girl", "past:delta-sandals=ask !done:delta-sandals", {"He only has the one foot? And it never crossed his mind to say so? Bring me the lot. I have an idea."});
	f.Say("mill-girl", "done:delta-sandals", {"Straw on the paddles, sole side out. It grips, and it does not squeak. Tell him they are walking at last. They walk all day.", "Doro thinks he fixed it. I let him.", "Basko came to look. He counted the turns and laughed until he had to sit down."});
	f.Say("mill-girl", "", {"Do not lean on that. It is wet, or it is oil."});
	f.Say("sandal-wheel", "", {"Straw, a grown man's size, left foot. The sole is clean. Nobody has ever stood in it."});
	f.Say("sandal-1", "", {"Left. Dry on top, so it has not been in the water long. Somebody has tied the straps in a neat bow."});
	f.Say("sandal-2", "", {"Left. It came down the main arm, not the ditch. Whoever threw it stands higher up."});
	f.Say("sandal-3", "", {"Left. It never reached the water. On the bank above there is one footprint, then a round hole, then a footprint."});
	f.Only("basko", "past:delta-sandals=trail");
	f.Say("basko", "at:delta-sandals=ask", {"Do not look at me like that. They come in pairs. I do not. Twenty years of left ones, and this spring the cupboard was full."});
	f.Say("basko", "at:delta-sandals=sack", {"They have never been anywhere. I thought they ought to travel. A mill, you say? Round and round? They would like that.", "The sack is behind me. There are nineteen in it. I kept one. One should keep one."});
	f.Say("basko", "done:delta-sandals night", {"All six lit. You can see the weirs from the market now, if there is anybody there to look."});
	f.Say("basko", "done:delta-sandals", {"If you ever meet a man with no right foot, tell him where I live. My size. He will know.", "I walked down to the mill. I heard them before I saw them. Flap, flap. Like a family."});
	f.Say("basko", "", {"It is nice here. Never mind the splash."});

	// --- Forty Paces -----------------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "delta-paces"; d.name = "Forty Paces"; d.giver = "levee-clerk"; d.region = Region::ReedDelta; d.xp = 350;
		QuestStep clay = Carry("clay", "Carry two baskets of clay from the pit to the leak in the heron stretch, beside the crossroads", {"clay-1", "clay-2"}, "levee-leak");
		QuestStep board = Carry("board", "The name board lies in the channel north of the road. Bring it back to his stretch", {"heron-board"}, "levee-leak");
		d.steps = {clay,
			Wait("night", "Sit by the fresh clay until night, and see who keeps this stretch", "night", OnLand(566.f, 2726.f), 900.f),
			Talk("keeper", "Speak to the man on the bank", "heron-ghost"),
			board,
			Talk("book", "Tell the clerk how Heron is spelled", "levee-clerk")};
		d.thanks = "Heron. Seven of them. Forty paces, in good standing. I have paid their fee myself, and I have never done that.";
		d.change = "The Heron stretch has its name back and a lamp on it. You can rest there, and travel to it.";
		d.off = {L(2)}; d.on = {L(6)}; d.stop = "heron-stretch";
		q.defs.push_back(d);
		q.stopDefs.push_back({"heron-stretch", "The Heron Stretch", OnLand(563.f, 2729.f, 0.1f), 60.f});
	}
	f.Ask("delta-paces", {"Every family keeps forty paces of this bank, and I keep the book. I pace it each morning, out loud. You have just cost me thirty-nine.",
		"One stretch belongs to the herons. So it says: Heron, forty paces, never late, never short. I send them the bill every spring. They are birds.",
		"Last night it sprang a leak, the first in twelve years. Clay lies in the pit past the crossroads. Two baskets. Then find out who I have been billing."});
	f.Say("levee-clerk", "at:delta-paces=clay", {"The pit is north of the crossroads. Press it down with your heel, not with your toes. Forty-one. No."});
	f.Say("levee-clerk", "at:delta-paces=night", {"It has always been done by morning. So somebody does it before morning. I am a clerk, I can work that out."});
	f.Say("levee-clerk", "at:delta-paces=keeper", {"A man? With sleeves? Then go and ask him his name. That is all I want from anybody."});
	f.Say("levee-clerk", "at:delta-paces=board", {"There was a house there. I was a girl. I have written birds for twelve years."});
	f.Say("levee-clerk", "at:delta-paces=book", {"With a capital letter. With a capital letter! It was a family. Give me the pen. No, that one, the good one."});
	f.Say("levee-clerk", "done:delta-paces chose:delta-gates=market", {"The market families paid early. The terrace families paid too, exactly, in very small coins.", "I say good morning to the Heron stretch. Something says it back, but only before it is light."});
	f.Say("levee-clerk", "done:delta-paces chose:delta-gates=terraces", {"The terrace families sent rice instead of coins. There is no column for rice. I have drawn one.", "I say good morning to the Heron stretch. Something says it back, but only before it is light."});
	f.Say("levee-clerk", "done:delta-paces", {"Forty. All of it, without a stop. Did you hear? Nobody spoke.", "I say good morning to the Heron stretch. Something says it back, but only before it is light."});
	f.Say("levee-clerk", "", {"Thirty-eight. Thirty-nine. Now I have to begin again."});
	f.Only("heron-ghost", "at:delta-paces=night night"); f.Only("heron-ghost", "past:delta-paces=night !done:delta-paces"); f.Only("heron-ghost", "done:delta-paces night");
	f.Say("heron-ghost", "at:delta-paces=keeper", {"Heron is a name. We were seven. The water took the house, and the board with the name on it, and then birds moved in, and I was too tired to explain."});
	f.Say("heron-ghost", "at:delta-paces=board", {"It lies in the channel, face down. I can lift clay. I have never been able to lift that.", "They bill us every spring. I am so glad that they do."});
	f.Say("heron-ghost", "at:delta-paces=book", {"It hangs straight. My wife would say that it does not. It does."});
	f.Say("heron-ghost", "", {"Mind the soft place. I have nearly done.", "Forty paces. You get to know them. That one there is shy."});

	// --- What can be earned here besides ---------------------------------------------------------------------------------
	constexpr Region here = Region::ReedDelta;
	Bounty(q, w, "weir-teeth", here, Weapon::TeethOfTheWeir, "Only the Livers",
		"Wanted: Marten the Poacher. Opens other people's traps, takes the livers and leaves the eels. Last seen at the first weir upstream. Bring his trident, or bring him.",
		OnLand(204.f, 2879.f),
		{{OnLand(198.f, 2965.f), "An eel trap, slit from end to end. Bare feet went out along the beam of the weir, and a dog's beside them. They did not come back."},
			{OnLand(166.f, 2978.f), "The feet again, and a trail of scales. They turn upstream through the reeds, toward the smoke."}},
		"delta-poacher", "You came about the eels? Take the eels. I have never touched an eel, only the livers.");
	f.Ask("rainsong", {"Everybody wants a blade. I want to make something that is of some use in the rain.",
		"Black reed for the ribs, the silk of a kite, and a brass pin out of the river mud. The kite is on the roof of the hall. It has been up there since the wedding."});
	Commission(q, w, "rainsong", here, Weapon::Rainsong, "Something for the Rain", "smith-delta",
		{{"black reed for the ribs", OnLand(226.f, 2960.f), "cut"}, {"the silk of a kite", Vec3(224.f, 2914.f, 10.78f) * kM, "climb"}, {"a brass pin", OnLand(200.f, 2991.f), "dig"}},
		"Reed, silk, and a pin to keep the two of them together. Open it in the rain. Not at me.");
	Cache(q, w, "rice-knife", here, Weapon::RiceKnife, "After the Last Hen",
		{{OnLand(324.f, 3126.f), "A sickle, cut into the boundary stone. The blade points up the terraces. Under it: AFTER THE LAST HEN."},
			{OnLand(354.f, 3146.f), "The sickle again, and three small owls. The handle points uphill, at the tallest grass."}},
		OnLand(366.f, 3154.f), "night");
	f.Ask("sleeping-bird", {"Floats. Cork, a quill, and two coats of red. I have hung six over the water, and one of them swings.",
		"There is a kingfisher asleep under the quay. Shoot at whatever you like, but no gun, and do not splash about. He has had a difficult year."});
	Marksman(q, w, "sleeping-bird", here, Weapon::Kingfisher, "Do Not Wake the Bird", "lieke", OnLand(173.f, 2834.f),
		{{Vec3(186.f, 2822.f, 1.7f) * kM, {}, 0.f, 0}, {Vec3(192.f, 2830.f, 1.4f) * kM, {}, 0.f, 0}, {Vec3(198.f, 2837.f, 2.2f) * kM, {}, 0.f, 0}, {Vec3(184.f, 2836.f, 1.3f) * kM, {}, 0.f, 0},
			{Vec3(203.f, 2826.f, 2.6f) * kM, {}, 0.f, 0}, {Vec3(196.f, 2818.f, 2.f) * kM, Vec3(0.f, 3.f, 0.f) * kM, 5.f, 0}},
		60.f, "silent");
	f.Ask("both-banks", {"My brother lives over there. We have not spoken since he moved. We shout about it every day.",
		"I say nobody can run over the beam, round his net pole and back before I have finished shouting. He says so too. It is the only thing we agree on.",
		"If you do it, you get the clubs. One is his and one is mine. We stopped trusting each other with both."});
	RegionTrial(q, w, "both-banks", here, Weapon::TwinBanks, "Both Banks", "gijs", TrialKind::Race,
		{OnLand(201.f, 2961.f), Vec3(191.f, 2965.5f, 1.05f) * kM, Vec3(171.f, 2974.5f, 1.05f) * kM, OnLand(160.f, 2990.f), Vec3(171.f, 2974.5f, 1.05f) * kM, Vec3(191.f, 2965.5f, 1.05f) * kM, OnLand(206.f, 2952.f)}, "", 60.f);
	f.Say("smith-delta", "done:rainsong rain", {"Is it open? Good. Listen to it. I got one of the ribs a little wrong, and I would not change it now."});
	f.Say("smith-delta", "done:rainsong", {"Boat nails again. A whole box of them. You have spoiled me for boat nails.", "I used to think the wedding was a waste of a good kite."});
	f.Say("smith-delta", "", {"Boat nails, eel hooks, and now and then something with a temper. Bring silver and salvage."});
	f.Say("lieke", "night", {"He sleeps with his beak on his chest. I know people who do that. They are less blue."});
	f.Say("lieke", "done:sleeping-bird", {"He took a fish off the third float this morning. Afterwards he looked at the float for a long time.", "He is awake. He is not pleased about it, but it was not you."});
	f.Say("lieke", "", {"I carve floats. The kingfisher sits on them and thinks he has caught something."});
	f.Say("gijs", "night", {"We stop when it gets dark. Shouting at night is rude. His lamp is still on. I used to put it out for him."});
	f.Say("gijs", "done:both-banks", {"He shouted something when you came back over the beam. I think it was a compliment. I have shouted it back to him.", "He says your left foot was wet. He has always been like that."});
	f.Say("gijs", "", {"He is saying that it is my fault. Can you hear him? He is saying it very clearly."});
}
} // namespace ab
