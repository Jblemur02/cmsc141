#include "SourceKit.h"

// Stillwater Reach: "Who Paid", its errands and its people. What stands for it in the world is in PlacesStillwater.cpp.
namespace ab
{
using namespace kit;
namespace
{
constexpr Region kHere = Region::StillwaterReach;

/** The queue holds four thousand tokens for a boat that will never call them. Somebody has read the list, and somebody has to decide what they are told. */
void WhoPaid(QuestLog& q)
{
	QuestDef d;
	d.id = "who-paid"; d.name = "Who Paid"; d.giver = "copyist"; d.kind = QuestKind::Deed; d.region = kHere; d.xp = 450;
	// It begins with the page the main line sends him to. Until he has read that, she only answers for the shelves.
	d.when = "note:note-manifest";
	d.steps = {
		Talk("caller", "Find the caller of numbers at the rails, where Callers' Row meets the spit", "queue-caller"),
		Carry("key", "Swim out to the low barge left of the causeway, and carry the clock key up the landing steps to the works in the terminal", {"clock-key"}, "hall-clock"),
		Defend("hold", "The clock strikes, and the collectors hear it. Hold the doors of the terminal, and Ysolde with them", OnLand(116.f, 5450.f), 1700.f, {{Foe::Watchman, Foe::Watchman}, {Foe::Watchman, Foe::Veiled}, {Foe::Halberdier, Foe::Watchman, Foe::Slinger}}, "queue-caller", "They have stopped the clock again. Go back to the doors."),
		Decide("queue", "Ring the closing bell and tell them, or turn the wheel to the next number and let them wait", "queue"),
		Use("lamp-1", "See to the lamp by the ticket windows. It wants oil, or it wants to go out", {"hall-lamp-1"}),
		Use("lamp-2", "Then the lamp by the far benches", {"hall-lamp-2"}),
		Use("lamp-3", "Then the last one, by the doors", {"hall-lamp-3"})};
	d.quiet = {"lake-collectors"};
	d.thanks = "Nineteen years I copied it. You read it once, and look at the lake."; d.change = "The collectors have left the shore road, and the terminal is what you made of it.";
	q.defs.push_back(d);

	ChoiceDef c;
	c.id = "queue"; c.quest = "who-paid"; c.title = "Four thousand tokens, one boat";
	c.question = "It departs when full, it takes one fare, and it is not coming for them. They could be told tonight. Or a number could be called, as on every evening, in a warm hall with soup.";
	c.side[0] = {"tell", "closing-bell", "Ring the closing bell and tell them", "They go home, those who still have one. The terminal empties, and the lamps go out behind them. What somebody in the queue still wants of you goes home with them.", "For a breath nobody moves. Then a man folds his chair, and it is the loudest thing on the lake.", {LayerOf(kHere, 4)}, {LayerOf(kHere, 0)}, {}, {}, ""};
	c.side[1] = {"call", "number-wheel", "Turn the wheel to the next number", "They stay, warm and fed and one step nearer. The hall stays lit. Nobody has lied to them who did not lie before.", "4,104. Somewhere at the back a woman says: here. Four thousand people move up by one.", {LayerOf(kHere, 5)}, {}, {}, {}, ""};
	q.choices.push_back(c);

	FolkBook& f = q.folk;
	// The three lamps in the hall burn unless they have been told, and after that they go out one at a time.
	const char* lamps[] = {"lamp-1", "lamp-2", "lamp-3"};
	for (int i = 0; i < 3; ++i) { f.Show(LayerOf(kHere, i + 1), "!chose:queue=tell"); f.Show(LayerOf(kHere, i + 1), std::string("!past:who-paid=") + lamps[i]); }

	f.Ask("who-paid", {"So it says who paid. I copied that page four times and never looked.", "There is a queue across the water. Four thousand one hundred and seventeen people with a number, for a boat that takes one fare.", "Ysolde calls the numbers, at the rails. Somebody who has read the list ought to go and stand in front of her. I would come along, but I have the ink on."}, "note:note-manifest");
	// These come before what the main line has given her to say once he has read the page.
	std::vector<FolkRule> first;
	first.push_back({"copyist", "at:who-paid=caller", {"Ysolde, at the rails. You will hear her before you see her."}, {}});
	first.push_back({"copyist", "at:who-paid=key", {"A clock that was paid for and never collected. I have the receipt here. I have forty of that receipt."}, {}});
	first.push_back({"copyist", "at:who-paid=queue", {"I can write down what you tell them. I cannot tell you what to tell them."}, {}});
	first.push_back({"copyist", "ending:none done:who-paid chose:queue=tell", {"The lamps went out over there last night, one after the other. I counted. It is a habit.", "Somebody came in to ask if his name was on a list. It was. He asked me to cross it out, and he watched me do it."}, {}});
	first.push_back({"copyist", "ending:none done:who-paid chose:queue=call", {"I have a new list to copy. Numbers called, one each evening. I read this one.", "At that speed she is through in fourteen years. I have worked it out twice. I like the hall being lit."}, {}});
	f.rules.insert(f.rules.begin(), first.begin(), first.end());

	f.Once("queue-caller", "at:who-paid=caller", "caller-reads", "Four thousand one hundred and three. No? You have no number either. You have read something. It makes people walk like that.");
	f.Once("queue-caller", "at:who-paid=caller", "caller-clock", "Do not say it here. They would not believe you, and they would not believe me. They believe the clock, and the clock was paid for and taken away.");
	f.Say("queue-caller", "at:who-paid=caller", {"Its key lies on the low barge by the causeway. Wind it. When it strikes they will look up, and then somebody has to say something."});
	f.Say("queue-caller", "at:who-paid=key", {"I have come over already. One of us has to look as if this were planned.", "The low barge, left of the causeway. Everything lies on it that was paid for and never fetched. Do not look too long."});
	f.Say("queue-caller", "at:who-paid=hold", {"The collectors sell the places. A clock that runs is bad for them. Stay in front of me, please, I bruise."});
	f.Say("queue-caller", "at:who-paid=queue", {"The bell, and I say it. Or the wheel, and I say the next number. I can say both. I have practiced both, at home, to the wall."});
	f.Say("queue-caller", "chose:queue=tell", {"I said it. Then I said it again for the ones at the back. My voice held. It has nothing to do now, so I read to Agnes's husband.", "Sometimes I still call one. At home. Nobody comes, and that is how it should be."});
	f.Say("queue-caller", "chose:queue=call", {"4,104 is a baker. She cried, and then she handed out rolls. One a night. I can do one a night.", "They ask if it is true that the boat comes. I say: I call the numbers. That is true."});
	f.Say("queue-caller", "", {"Four thousand one hundred and three. Is four thousand one hundred and three here?", "I call each of them three times. Then I wait, for as long as I would want to be waited for."});
	// She walks over while he is in the water. Nobody appears out of the air in front of him.
	f.Stand("queue-caller", "at:who-paid=key", OnLand(112.f, 5450.f), 0.f); f.Stand("queue-caller", "at:who-paid=hold", OnLand(112.f, 5450.f), 0.f); f.Stand("queue-caller", "at:who-paid=queue", OnLand(112.f, 5450.f), 0.f);
	for (const char* l : lamps) { f.Stand("queue-caller", std::string("at:who-paid=") + l, OnLand(112.f, 5447.f), 180.f); }
	f.Stand("queue-caller", "chose:queue=tell", OnLand(516.4f, 5399.f), 90.f); f.Stand("queue-caller", "chose:queue=call", OnLand(113.f, 5458.4f), 0.f);

	f.Say("queue-first", "active:who-paid chose:queue=tell", {"I am going. I am only folding the chair. It has not been folded in six years, and it does not want to."});
	f.Say("queue-first", "chose:queue=tell", {"Number 3. I have it here. My wife said: come in, the soup is cold. The soup was from six years ago. She has a dry way about her.", "I fish. I sit on the pier and nobody is behind me. I look round now and then."});
	f.Say("queue-first", "chose:queue=call", {"She called 4,104 and I moved up. I know. I am at the front. I moved up all the same.", "Warm, light, soup at six. I have been in worse lives."});
	f.Say("queue-first", "", {"Three. Not one, not two. I have never seen one or two.", "They lay people's fares in a box. I have seen the box. It is not a big box."});
	f.Stand("queue-first", "chose:queue=tell", OnLand(-163.f, 5494.f), 0.f);
	f.Say("queue-child", "active:who-paid chose:queue=tell", {"One moment. There are nine hundred and six boats, and I have two pockets."});
	f.Say("queue-child", "chose:queue=tell", {"I took all my boats home. Mother says they may stay if they stay in one room.", "I let one go with the number on it. It went round the lamp twice and then it left."});
	f.Say("queue-child", "chose:queue=call", {"I fold a boat for every number she calls. I have to fold slowly now or I get ahead of her.", "When I am called I shall be a hundred and four. I shall want a seat by the window."});
	f.Say("queue-child", "", {"I was seven when I got it. I fold faster now.", "There is a grown-up in front of me who talks to his shoe."});
	f.Stand("queue-child", "chose:queue=tell", OnLand(472.4f, 5247.f), 200.f, OnLand(466.4f, 5233.f));
	f.Say("queue-mason", "active:who-paid chose:queue=tell", {"So. Then I could be home by Thursday. I have been saying Thursday to myself since the bell. What day is it today?"});
	f.Say("queue-mason", "chose:queue=tell", {"Four years. Anke is nine. I asked her to stop a moment so that I could look, and she said: Papa, you are holding up the road.", "I stand in the door and let people through. It wears off, Berta says. Like dust."});
	f.Say("queue-mason", "chose:queue=call", {"I have written home that we have moved up. I have written that it is warm. Then I did not know what else to write, so I drew the soup.", "I do the bread for the whole bench now. Straight slices. They clap."});
	f.Say("queue-mason", "", {"I cut stone. Here there is nothing to cut. I cut my bread very straight.", "I have a girl in the Basalt March. She was five when I sat down here. I hear that the K is giving her trouble."});
	f.Stand("queue-mason", "chose:queue=tell", OnLand(-768.4f, 5047.f), 270.f);
	f.Say("queue-soup", "active:who-paid chose:queue=tell", {"Nobody leaves with an empty stomach. They have waited for years, they can wait for a ladle."});
	f.Say("queue-soup", "chose:queue=tell", {"I cooked for four thousand, and sixty came. They ate until they had to sit down. Then they left, and they all said good night. Nobody ever had.", "Smaller pot. It turns out that it needed salt all along."});
	f.Say("queue-soup", "chose:queue=call", {"Right by the doors now. I do not even have to shout. Six o'clock, and they come in order of number, the lambs.", "4,104 brought rolls. We are practically a village."});
	f.Say("queue-soup", "", {"Eel soup. It was carp soup, but the carp got to know me.", "They never leave the line for it. I carry it to them. I have the arms of a rower."});
	f.Stand("queue-soup", "chose:queue=call", OnLand(118.f, 5434.6f), 0.f);
	q.goods.push_back({"queue-soup", "chose:queue=tell", "herbs", "Eel broth, reduced from a very large pot", 9}); q.goods.push_back({"queue-soup", "chose:queue=call", "herbs", "Eel broth, ladled in order of number", 9});
	q.goods.push_back({"queue-soup", "chose:queue=tell", "salvage", "Forty spoons nobody came back for", 14}); q.goods.push_back({"queue-soup", "chose:queue=call", "salvage", "Forty spoons, the old ones, now there are new", 14});

	f.Sound("chose:queue=call", OnLand(113.f, 5458.4f), "talk", 19.f, 5200.f); f.Sound("chose:queue=call", OnLand(106.f, 5450.f), "note", 41.f, 4200.f);
	f.Sound("past:who-paid=key open:queue", OnLand(92.f, 5450.f), "clack", 3.f, 4200.f); f.Sound("chose:queue=tell", OnLand(120.f, 5450.f), "whistle", 53.f, 7000.f);
}

/** A net mender, one coin, and the people who are paid to bring it back. */
void LostCoin(QuestLog& q)
{
	QuestDef d;
	d.id = "lost-coin"; d.name = "The Coin That Comes Back"; d.giver = "strand-mender"; d.region = kHere; d.xp = 250; d.gift = Weapon::LostFare; d.rounds = 12;
	d.steps = {
		Carry("throw", "Swim out with the coin to the lamp over the deep place, and let it go there", {"wet-coin"}, "deep-place"),
		Wait("dawn", "Wait at the net racks of the Strandline for the morning", "dawn", OnLand(-164.f, 5476.f), 900.f),
		Hunt("prints", "Follow the wet feet from the shore. They went back without the coin", {"wet-1", "wet-2", "wet-3", "wet-4"}, "fare-returners", "They have slipped away between the houses. They have to come back for their bag."),
		Carry("bag", "Bring the bag of returned fares to Griet", {"fare-bag"}, "strand-mender")};
	d.thanks = "It did not come back this morning. I looked for it. I was nearly sorry."; d.change = "Nobody puts the fares back in the nets of the Strandline. Griet ties the coins in, one to a knot, and they ring.";
	d.on = {LayerOf(kHere, 6)}; d.quiet = {"fare-returners"};
	q.defs.push_back(d);

	FolkBook& f = q.folk;
	f.Ask("lost-coin", {"This one. Look at the notch. I threw it in at the turn of the year, off the pier, and in the morning it was in the net.", "I have thrown it four hundred times. It was my mother's fare. She did not take the boat in the end, she took up nets, and she wanted the lake to have its coin.", "Off the pier is not deep enough, perhaps. There is a lamp over the deep place. You swim, I can see that by the state of your boots."});
	f.Hail("strand-mender", "!active:lost-coin !done:lost-coin", "You there with the dry hair. Do you swim?");
	f.Say("strand-mender", "at:lost-coin=throw", {"Right under the lamp. Let it go, do not throw it. It has been thrown enough."});
	f.Say("strand-mender", "at:lost-coin=dawn", {"Now we sit here until it is light. If it is in the net tomorrow, then I want to see its feet."});
	f.Say("strand-mender", "at:lost-coin=prints", {"There. The same notch. And that puddle was not made by a coin."});
	f.Say("strand-mender", "at:lost-coin=bag", {"Somebody pays them to put back what the lake has been given. Bring me the bag. I would like to know whom I owe."});
	f.Say("strand-mender", "done:lost-coin chose:queue=tell", {"It has not come back. Since they were told over there, people come down to the pier at night and drop theirs in. Plop. Plop. I sleep well with that."});
	f.Say("strand-mender", "done:lost-coin chose:queue=call", {"It has not come back. Klaas sends me his number to look after, every winter. I tie it in beside the coins."});
	f.Say("strand-mender", "done:lost-coin", {"It did not come back this morning. I looked for it. I was nearly sorry.", "Two hundred and six fares in that bag. A sling was the only net I could think of that lets go."});
	f.Say("strand-mender", "rain", {"Rain is the lake putting something back as well. Nobody sends anyone after the rain."});
	f.Say("strand-mender", "", {"Every knot twice. The lake undoes one of them.", "I do not say what the nets are for. You did not ask, and I noticed."});
	f.Say("wet-1", "", {"Two people, barefoot. They came out of the lake heavy and stood by the net for a while."});
	f.Say("wet-2", "", {"Uphill. One of them limps. The other one waited for him."});
	f.Say("wet-3", "", {"A puddle, and a receipt in it: returned, one fare, with a notch. Two strokes for wages."});
	f.Say("wet-4", "", {"They have seen the light behind you. From here on they ran."});
	f.Sound("done:lost-coin", OnLand(-171.f, 5476.f), "bell", 23.f, 3200.f);
}

/** A man has gone home to lie down, and the woman behind him will not step over his shoe. */
void Number212(QuestLog& q)
{
	QuestDef d;
	d.id = "number-212"; d.name = "The Shoe in the Queue"; d.giver = "queue-213"; d.region = kHere; d.xp = 300; d.heals = 1;
	d.when = "!chose:queue=tell";
	d.steps = {
		Wait("stand", "Stand in for number 4,112 behind his shoe, at the rails, until the evening number is called", "dusk", OnLand(509.4f, 5476.f), 700.f),
		Talk("wife", "Ask at the lit window in Callers' Row, where the road comes in, what has become of 4,112", "wife-212"),
		Carry("soup", "Carry Agnes's bowl of soup down to Fenna at the rails, and mind the lid", {"soup-bowl"}, "queue-213", true, "Spilt. Agnes has filled another one. She did not ask."),
		Talk("back", "Tell Fenna that he is asleep", "queue-213")};
	d.thanks = "I have moved up behind the shoe. We are getting on, the shoe and I."; d.change = "Two people eat supper together in Callers' Row, and one of them has stopped looking at the door.";
	q.defs.push_back(d);

	FolkBook& f = q.folk;
	f.Ask("number-212", {"See the shoe? That is 4,112. He said: hold my place, I am only going to look at the lake. That was on Tuesday.", "If she calls him and he is not here, I have to step over it. I have stood behind that man for four years. I am not stepping over his shoe.", "Stand by it for me until the evening number. A shoe with somebody beside it is a person. After that we shall think."});
	f.Say("queue-213", "at:number-212=stand", {"A little to the left. He stands on the outside of his feet. That is good. You look tired enough."});
	f.Say("queue-213", "at:number-212=wife", {"Nobody called. Go and ask up the road. He always looked at the same window when he said he was looking at the lake."});
	f.Say("queue-213", "at:number-212=soup", {"Did you find him? You smell of onions."});
	f.Once("queue-213", "at:number-212=back", "soup-hot", "This is soup. This is hot. Nobody has brought me anything hot that I did not queue for.");
	f.Say("queue-213", "at:number-212=back", {"Asleep? In a bed? Then he does not need the shoe tonight. Tell her that I shall bring it round. I shall bring the bowl as well."});
	f.Say("queue-213", "chose:queue=tell", {"I took the shoe back to him myself. He asked who I was. Four years. He had only ever seen my number."});
	f.Say("queue-213", "done:number-212 chose:queue=call", {"I go up to Agnes's at six and I am back before the number. The queue does not mind. I asked it."});
	f.Say("queue-213", "done:number-212", {"I have moved up behind the shoe. We are getting on, the shoe and I.", "She puts a potato in. You only notice at the bottom."});
	f.Say("queue-213", "", {"I keep my place. It is the only thing I own that nobody has asked to borrow."});
	f.Once("wife-212", "at:number-212=wife", "wife-asleep", "4,112? He came in to look at the lake from the window, and lay down, and that was on Tuesday. He had not slept lying down in four years.");
	f.Say("wife-212", "at:number-212=wife", {"I will not wake him, and I will not lie either. That woman has stood behind him all this time. She must be frozen. Here, the bowl. Do not run with it."});
	f.Say("wife-212", "at:number-212=soup", {"Both hands. And do not run with it."});
	f.Say("wife-212", "chose:queue=tell", {"He is awake. He came down the stairs, and I had to tell him twice. Then he chopped wood until it was dark.", "Four chairs. I had to borrow one. I did not know that we would need four chairs."});
	f.Say("wife-212", "chose:queue=call", {"He goes down again in the mornings. But he sleeps here. I told him: a number can wait, it has practice.", "Fenna comes at six. She counts the potatoes. I put in a different number each time."});
	f.Say("wife-212", "done:number-212", {"Still asleep. He turned over yesterday. It was quite an event."});
	f.Say("wife-212", "night", {"The light stays on. He gave me the number so that I should know where he is. I put up a lamp so that he should."});
	f.Say("wife-212", "", {"He is asleep. If you must talk, talk like a cat walks."});
	f.Stand("queue-213", "chose:queue=tell", OnLand(521.6f, 5401.6f), 180.f);
}

/** The four weapons of the reach that are found and not told. */
void Found_(QuestLog& q, const World& w)
{
	Bounty(q, w, "debt-collector", kHere, Weapon::DebtCollector, "One Place, Sold Eleven Times",
		"Wanted: Rutger Full-Sum. Sells places in the queue to people who have one, and rounds up. Took the shore road east with a cart. Do not lend him anything.",
		OnLand(527.f, 5444.f), {{OnLand(530.f, 5500.f), "A strip of tokens, torn off a roll. Not one of them has a number. The wheels go on uphill to the north, away from the water."},
			{OnLand(604.f, 5484.f), "A receipt: one place, sold eleven times. The ink is still wet on the eleventh. The wheels turn east here, toward the slope with the crates."}},
		"full-sum", "You owe me for the time you spent looking. I round up.");
	q.defs.back().thanks = "The board has been paid in small change, by eleven people. On top of it lies what he collected with.";

	q.folk.Ask("boatwright", {"You swim like somebody who has never been told about oars. I could cut you one, with an edge on it.", "I need an ash pole from the hill behind the houses, copper nails out of the wreck on the beach, and a pot of pitch.", "The pitch boilers up west will not sell. They boil it for the counters' boats, and they throw things."});
	Commission(q, w, "boatwright", kHere, Weapon::Boatwright, "An Oar With an Edge", "strand-boatwright",
		{{"an ash pole", OnLand(-284.f, 5516.f), "cut"}, {"a handful of copper nails", OnLand(-153.f, 5440.f), "lies"}, {"a pot of pitch", OnLand(-328.f, 5489.f), "guarded:pitch-boilers"}},
		"Pole, nails, pitch. There. It rows, it steers, and it takes the head off a reed. Two rafts lie on the shore and wait for somebody who has one.");
	q.folk.Say("strand-boatwright", "done:boatwright", {"One raft lies below the houses here, the other across, below the stalls. Put the blade in and lean. They want to float."});
	q.folk.Say("strand-boatwright", "chose:queue=tell", {"Eight skiffs sold in one evening. They all wanted to row themselves. They all rowed in circles, with a lamp. It was the best night I have ever had."});
	q.folk.Say("strand-boatwright", "chose:queue=call", {"I built a bench for the hall. Oak. They have asked me for forty. I said: forty, and then you will never leave. They did not laugh."});
	q.folk.Say("strand-boatwright", "ending:any", {"A boat that takes one fare one way. I would be ashamed to have built that."});
	q.folk.Say("strand-boatwright", "", {"It floats. I would not promise you more than that about anything.", "The paper ones have been out there for seven years. I go and look at them. I cannot find the seam."});

	Cache(q, w, "paper-crane", kHere, Weapon::PaperCrane, "Cranes That Do Not Migrate",
		{{OnLand(-64.f, 5178.f), "A folded crane, scratched small into the edge of a shelf. Its beak points along the street of lists, to where the street ends."},
			{OnLand(-130.f, 5314.6f), "The crane again, and now it flies. The beak points at the houses on the west shore. Beside it: PAST THE LAST ROOF."},
			{OnLand(-243.f, 5448.6f), "Seven cranes, all of them flying west, away from the water. The last one hangs from a string with small bells on it. IT TURNS IN THE WIND."}},
		OnLand(-300.f, 5451.f), "wind");
	q.defs.back().thanks = "Forty cranes, folded from sheet iron. On the last wing somebody has written: for when paper is not enough.";

	const auto Pole = [](float x, float y) { return OnLand(x, y, 5.95f); };
	Marksman(q, w, "final-witness", kHere, Weapon::FinalWitness, "What She Saw", "bell-watch", OnLand(-166.f, 5491.f),
		{{Pole(-140.f, 5484.f), {}, 0.f, 0}, {Pole(-137.f, 5488.f), {}, 0.f, 0}, {Pole(-139.f, 5493.f), {}, 0.f, 0}, {Pole(-141.f, 5498.f), {}, 0.f, 0}, {Pole(-142.f, 5479.f), {}, 0.f, 0},
			{Vec3(-146.f, 5490.f, 30.f) * kM, Vec3(0.f, 250.f, 0.f), 7.f, 0}},
		60.f, "silent");
	q.folk.Ask("final-witness", {"I watch the bell. At night somebody rows by without a lamp, and I say nothing, and in the morning I am sorry.", "Six coins, over the water. No gun. People are asleep, and the lake carries. Hit them, and you may have my grandmother's bow. She said something, once."});
	q.folk.Say("bell-watch", "done:final-witness", {"I shouted, last night. Only: hey. He put a lamp on. It was my neighbor."});
	q.folk.Say("bell-watch", "done:lost-coin", {"So I was right about the barefoot ones. Two of them, one limps. I had written it down. Nobody asked."});
	q.folk.Say("bell-watch", "chose:queue=tell", {"I counted them as they rowed home. Four hundred lamps by midnight, and then I had to blink."});
	q.folk.Say("bell-watch", "", {"I saw it. I always see it. Nobody ever asks.", "Coins hang better than cups. The gulls stole the cups."});
}

void Talk(QuestLog& q)
{
	FolkBook& f = q.folk;
	f.Say("@stillwater", "night", {"At night you can hear the paper boats touch. It sounds like somebody turning pages.", "Lamp out, shutters open. We like to hear the numbers."});
	f.Say("@stillwater", "rain", {"The rain does not make the boats sink. We have stopped asking.", "Bring the pages in. No, leave them. They are used to it."});
	f.Say("@stillwater", "ending:take chose:queue=tell", {"Somebody rang the bell for us and told us. I would like to thank him. Nobody can describe him.", "A passenger has landed on your side, they say. The first one. So it can be done."});
	f.Say("@stillwater", "ending:take", {"A passenger has landed on your side, they say. The first one. So it can be done."});
	f.Say("@stillwater", "ending:keep", {"The boat lies still at berth four. Children climb on it. In seven years nobody dared to touch the rope.", "They say that two of you went in, and that there is one stone with both names on it now. Good handwriting, I hear."});
	f.Say("@stillwater", "chose:queue=tell", {"I have three relatives back. I had only sent two.", "It is dark out there on the island. You get used to it. I can see the stars over it now, and I am not sure that I like them.", "He came in with the chair still under his arm. He has not put it down yet.", "The benches are for sale. One side worn, one side new."});
	f.Say("@stillwater", "chose:queue=call", {"4,104. It went through the whole Row. We came out of our doors.", "The hall is lit up like a wedding. I row my mother her supper, and I row home by that light.", "My uncle is forty numbers off. By her count that is forty evenings. He has had his collar starched.", "The collectors are gone. A place in the queue costs what it should: nothing, and your patience."});
	f.Say("@stillwater", "past:who-paid=key open:queue", {"The clock struck. It has not struck since I have had gray hair. What time is it?"});
	f.Say("@stillwater", "note:note-manifest open:queue", {"You have been up at the terrace. You are walking like somebody who carries a full cup.", "Over there they still believe in the boat. I row out twice a week with bread and I say nothing. It is a long way to row."});
	f.Say("@stillwater", "rung:stillwater", {"The bell rang, and for a while nobody on the lake said a number."});
	f.Say("@stillwater", "freed:ledger-hall", {"You can walk past the Ledger Hall again. The copyists wave. They have ink up to here."});
	f.Say("@stillwater", "", {"You have not taken a number? Good. No, I only say that.", "Every count on this lake is one short. Or one over. We blame the clerks.", "My brother is in the queue. He waves. I wave. We have been doing that for five years."});
	f.Say("freed-ledger-hall-trader", "chose:queue=tell", {"I have a pile of tokens to pulp. Every one has been held so long that the number is gone and the thumb is still there."});
	f.Say("freed-ledger-hall-trader", "chose:queue=call", {"I print the evening number. One sheet a day. It is the best paid sheet I have, and I do not charge for it."});
	f.Say("freed-pilgrim-pens-trader", "chose:queue=tell", {"They come through here on their way home, by the dozen. I cook what they ask for. They all ask for what they had on the last day before."});
	f.Say("freed-pilgrim-pens-trader", "chose:queue=call", {"I send a barrel over to the hall on Fridays. Forty-one ladles. Then I start again."});
}
} // namespace

void QuestsStillwater(QuestLog& q, const World& w)
{
	WhoPaid(q); LostCoin(q); Number212(q);
	Found_(q, w);
	Talk(q);
}
} // namespace ab
