#include "SourceKit.h"

// Drowned Harbor: what burns, and for whom. Mara's five lamps are lit, and now they want to be fed.
namespace ab
{
using namespace kit;

namespace
{
/** One cask of oil until the spring. */
void OilForOneLight(QuestLog& q)
{
	const Vec3 quay = OnLand(-1318.f, 264.f);
	QuestDef d; d.id = "short-oil"; d.name = "Oil for One Light"; d.giver = "mara"; d.region = Region::DrownedHarbor; d.xp = 450; d.when = "done:tide-lamps";
	d.steps = {
		Use("plates", "Wipe the salt off the plates under three of the tide lamps", {"lamp-plate-1", "lamp-plate-3", "lamp-plate-5"}),
		Wait("dark", "Stand on the quay by the old light until night, and see what comes in", "night", quay, 1200.f),
		Defend("ashore", "A skiff has struck in the dark, and something is wading after the skipper. Hold the quay", quay, 1600.f, {{Foe::Husk, Foe::Husk}, {Foe::Husk, Foe::Husk, Foe::Watchman}}, "juro", "He has pushed off again, into the dark. He will try once more."),
		Decide("cask", "Carry the last cask to the quay light, or to the store of the tide lamps", "harbor-oil", "oil-cask")};
	d.thanks = "That is that, then. I have written it in the book under losses. I could not find a better page.";
	d.change = "There is one cask of oil less in the Drowned Harbor. Stand on the quay after dark, and see where it burns.";
	q.defs.push_back(d);
	FolkBook& f = q.folk;
	f.Ask("short-oil", {"You ought to know what you have lit. Five lamps, five boats. We burn one for each, so that they can find the way in as well.",
		"But they drink. There is one cask left until the spring, and the big light on the quay has been dry since the autumn.",
		"Read the plates under the lamps. Then stand on the quay tonight, and see what comes in. After that, tell me where it goes. I have changed my mind nine times."});
	f.Hail("mara", "done:tide-lamps !active:short-oil !done:short-oil ending:none", "You with the matches. We have to talk about oil.");
	f.Say("mara", "at:short-oil=plates", {"Mind the third one. Somebody scratches things under it. I pretend not to know who."});
	f.Say("mara", "at:short-oil=cask", {"It is standing by the ruined tower. Do not ask me. I have a cousin on the Patience, and a nephew on the water tonight."});
	f.Say("lamp-plate-1", "", {"\"THE PATIENCE. NINE HANDS AND A COOK.\" A scarf is tied round the post. It has been washed."});
	f.Say("lamp-plate-3", "", {"\"THE SECOND CHANCE. ALL HANDS.\" Below that, scratched with a nail: \"and the dog\"."});
	f.Say("lamp-plate-5", "", {"\"NAME NOT KNOWN. CAME ASHORE IN PIECES, IN THE SPRING.\" Somebody calls her Thursday. It is painted on, quite small."});

	ChoiceDef c; c.id = "harbor-oil"; c.quest = "short-oil"; c.title = "One cask until the spring";
	c.question = "The quay light would bring in whoever is still out there. The five lamps are for those who are not coming. There is oil for one or for the other.";
	c.side[0] = {"living", "quay-light", "Fill the quay light", "The big light burns, and boats come in at night. You can travel to the quay. The five tide lamps go dark.",
		"It coughs, and catches. Out on the water somebody who had stopped rowing begins again.", {Layer::DocksDark, LayerOf(Region::DrownedHarbor, 4)}, {Layer::DocksLit}, {}, {}, "quay-light"};
	c.side[1] = {"dead", "lamp-store", "Give it to the five lamps", "The five boats keep their lights, and what walks out of the sea will stay with them. The quay is dark, and the living wait for morning.",
		"The five flames stand up a little straighter. On the flats a figure stops wading, and turns to look at the third.", {LayerOf(Region::DrownedHarbor, 5)}, {}, {"harbor-husks", "harbor-bulwark"}, {}, ""};
	q.choices.push_back(c);
	q.stopDefs.push_back({"quay-light", "The Quay Light", OnLand(-1318.f, 262.f, 0.1f), 270.f});
	f.Only("juro", "at:short-oil=ashore"); f.Only("juro", "at:short-oil=cask"); f.Only("juro", "chose:harbor-oil=living");
	f.Only("gesa", "chose:harbor-oil=dead");
	f.Say("juro", "at:short-oil=cask", {"I steered by the smell of frying. It got me as far as the rock. A light would be better. Frying stops at nine."});
	f.Sound("chose:harbor-oil=living night", OnLand(-1333.f, 290.f), "splash", 26.f, 6000.f);
	f.Sound("chose:harbor-oil=dead night", OnLand(-1322.f, 212.f), "humming", 31.f, 5000.f);

	// For the living.
	f.Say("mara", "chose:harbor-oil=living ending:keep note:note-manifest", {"Rika wanted to work here. Seven years old. I said come back when you can lift a rope. She came back with a rope.", "One light, and the ships find us. I still go down to the other five and tell them why."});
	f.Say("mara", "chose:harbor-oil=living ending:take", {"Looking for a berth, stranger? Follow the light. Somebody saw to that. The page has a blot on it."});
	f.Say("mara", "chose:harbor-oil=living ending:none", {"Four boats in since the light. I say the names of the other five when I lock up. It takes one breath.", "The lamps are out, and nobody has reproached me. I would have liked it if somebody had."});
	f.Say("juro", "night", {"Look at that. You could read a letter by it. I have not got a letter."});
	f.Say("juro", "tide", {"High water, and I am on dry boards. I do not take it for granted. I knock on them."});
	f.Say("juro", "", {"I have smoked the first catch over the old lamp wicks. It tastes of five boats. In a good way.", "Sabo says that my mast is crooked. My mast is straight. It is the harbor."});
	q.goods.push_back({"juro", "chose:harbor-oil=living", "herbs", "Smoked eel, good for a bleed", 10});
	q.goods.push_back({"juro", "chose:harbor-oil=living", "stones", "Net weights, not needed any more", 4});
	f.Say("beacon-keeper", "chose:harbor-oil=living ending:take", {"The quay light is burning, and nobody can tell me who carried the oil. My husband used to say it was the vulgar one of the two."});
	f.Say("net-mender", "chose:harbor-oil=living ending:take", {"Torn nets, stranger, and I am glad of every one. Since the light burns they go out at night. Somebody filled it. He has not said so."});
	f.Say("@harbor", "chose:harbor-oil=living ending:take", {"There is a light on the quay, so you have found us. We do not know whom to thank for it. We thank the oil."});
	f.Say("beacon-keeper", "chose:harbor-oil=living done:beacon ending:none", {"Two lights now. They blink at one another. He would have said that they were gossiping."});
	f.Once("beacon-keeper", "chose:harbor-oil=living ending:none", "heard-two-lights", "The quay light is burning. My husband used to say it was the vulgar one of the two. I sat at the window and cried, it was so vulgar.");
	f.Once("net-mender", "chose:harbor-oil=living ending:none", "heard-nets", "Torn nets. Six of them, in one week! I have not been this happy since the flood.");
	f.Say("@harbor", "chose:harbor-oil=living ending:none", {"There is a light on the quay again. I can see how old my coat is.", "The five lamps are out. I took my hat off to them this morning. They did not mind the dark, I think. They are used to it.", "A ship came in and pretended it had never been lost."});
	// For the dead.
	f.Say("mara", "chose:harbor-oil=dead ending:take", {"You look at those lamps as if you knew them, stranger. Five boats. Nobody has forgotten one of them. I check."});
	f.Say("mara", "chose:harbor-oil=dead ending:none", {"The boats lie out until morning, and I shout the depth to them. I have a good voice. It was wasted on paper.", "Nothing has come up the slip since. They stop at the lamps. They stand there as one does at a door."});
	f.Say("gesa", "night", {"I sit with him until the tide turns. We never talked this much."});
	f.Say("gesa", "rain", {"He would be wet through. He would say that it was nothing, and then he would be ill for a week."});
	f.Say("gesa", "", {"Forty years I have been cross with him for not wearing his scarf. I have tied it to the post. Now he cannot take it off.", "One of them comes every night as far as the third lamp and whistles. For the dog, I think."});
	f.Say("beacon-keeper", "chose:harbor-oil=dead ending:take", {"Five lamps down there, and all of them burning. Somebody gave them the last cask. I walk along there now. It is company."});
	f.Say("harbor-boy", "chose:harbor-oil=dead ending:take", {"Do you see the third lamp? There was a dog on that boat. A man filled the lamp and did not laugh about the dog. I forget what he looked like."});
	f.Say("@harbor", "chose:harbor-oil=dead ending:take", {"The husks come as far as the lamps, and take their hats off. Do the same, stranger. It is the custom here now."});
	f.Say("beacon-keeper", "chose:harbor-oil=dead done:beacon ending:none", {"Mine is the only light on this coast now that is meant for anybody with a pulse. I polish it twice."});
	f.Once("beacon-keeper", "chose:harbor-oil=dead ending:none", "heard-five-lights", "You gave them their oil. My husband has no lamp among the five, he drowned on a weekday, by himself. But I walk along there now. It is company.");
	f.Once("harbor-boy", "chose:harbor-oil=dead ending:none", "heard-the-dog", "I am the one who scratched it under the third lamp. About the dog. Do not tell Mara. He was called Biscuit.");
	f.Say("@harbor", "chose:harbor-oil=dead ending:none", {"The husks do not come up from the flats any more. They stop at the lamps and take their hats off. Those who have hats.", "Nobody lands after dark. We have started to go to bed. It is a scandal.", "Five lamps, five boats. My father is the second from the left."});
}

/** Three wicks in the channel, and somebody who has been lying off for three days because of them. */
void ThreeWicks(QuestLog& q)
{
	const Vec3 quay = OnLand(-1314.f, 252.f);
	QuestDef d; d.id = "three-wicks"; d.name = "Three Wicks Out"; d.giver = "sabo"; d.region = Region::DrownedHarbor; d.xp = 250; d.gift = Weapon::Wicklighter; d.rounds = 12;
	d.steps = {
		Carry("flame", "Carry the burning lamp over the flats to the red wick. Do not let anybody jog your arm", {"wick-lamp"}, "wick-red", true, "The glass is gone, and the flame with it. Sabo is lighting another. Ninety left in the box."),
		Use("out", "Swim out along the crooked jetty at low water. The white wick and the last one stand on sandbars there", {"wick-white", "wick-last"}),
		Wait("high", "Wait on the quay for high water, and for whoever can use it", "high-tide", quay, 1200.f),
		Talk("pilot", "Speak to the pilot who has come in", "kaya")};
	d.thanks = "Ninety matches left. I used one. I have not used only one since I was forty.";
	d.change = "Three wicks burn in the channel, red, white and one more. The pilot boat Heron lies at the quay.";
	d.on = {LayerOf(Region::DrownedHarbor, 6)}; d.off = {LayerOf(Region::DrownedHarbor, 1)};
	q.defs.push_back(d);
	FolkBook& f = q.folk;
	f.Ask("three-wicks", {"Ninety-one matches to a box. They print a hundred on it. I count, you see. It keeps the hands still. It used to.",
		"There are three wicks in the channel. Forty years I lit them from here, with a bow, one arrow for each. I look at the bow now, and it shakes.",
		"The pilot boat was due on Thursday. She will not come up a dark channel, she is too clever. Carry the lamp out to the red wick for me. Slowly. It is only glass."});
	f.Hail("sabo", "!active:three-wicks !done:three-wicks ending:none", "Steady hands? Show me. No, both of them.");
	f.Say("sabo", "at:three-wicks=flame", {"Over the flats while the water is out. Straight on. The red one is the one that is not lit. None of them are lit. The first one."});
	f.Say("sabo", "at:three-wicks=out", {"You will have to swim for it, while the sandbars are out. The match is waxed. You are not, but you will dry."});
	f.Say("sabo", "at:three-wicks=high", {"Now we wait for the water. I am very good at that."});
	f.Say("wick-white", "", {"The white wick takes the flame at once, as if it had only been resting."});
	f.Say("wick-last", "", {"Nobody has lit this one in years. A gull has built a nest beside it, and does not get up."});
	f.Only("kaya", "past:three-wicks=high");
	f.Say("kaya", "at:three-wicks=pilot", {"Three days we lay off. Then a red light, a white one, and one where there never was one. I said, that is Sabo or a very tidy fire. Tell him his daughter wants her supper."});
	f.Say("sabo", "done:three-wicks ending:take", {"The bow went to a young man with steady hands. I have his face here somewhere. It was a good face, I think."});
	f.Say("sabo", "done:three-wicks night", {"Red, white, and mine. I do not need to count to three. I do it anyway."});
	f.Say("sabo", "done:three-wicks", {"She ate two bowls and told me the channel was silted. That is how she says it.", "The boy wants to learn. I have shown him how to hold a match. He holds it like a fish.", "Shoot through a flame and the flame goes along. That is all there is to it. That, and forty years."});
	f.Say("kaya", "night", {"I could bring her in with my eyes shut now. I tried it. Do not tell my father."});
	f.Say("kaya", "tide", {"High water in the channel. Two fathoms, and a light at both ends. That is luxury."});
	f.Say("kaya", "", {"He says ninety. There were eighty-eight. I counted them while he slept.", "The gull on the last post has two eggs. We steer round her."});
	f.Once("harbor-boy", "done:three-wicks ending:none", "heard-apprentice", "I am learning wicks! I have to count to ninety and not talk. It is the not talking.");
	f.Once("net-mender", "done:three-wicks ending:none", "heard-heron", "The Heron is in. Her pilot asked for her father before she asked for the harbor dues. I let her off a third.");
}

/** Five weapons that lie about in a harbor, if one knows whom to ask. */
void HarborArms(QuestLog& q, const World& w)
{
	const Region here = Region::DrownedHarbor;
	FolkBook& f = q.folk;
	Bounty(q, w, "crab-claws", here, Weapon::CrabClaws, "Old Pinch", "\"SOUGHT: Old Pinch, breaker of wrecks, who no longer waits until they are wrecks. He has two axes. Both belong to the harbor. Bring them back, and keep them. Mara.\"", OnLand(-1228.f, 222.f),
		{{OnLand(-1256.f, 182.f), "Nails, drawn and laid out by size, all along the wall. They are ship's nails, and some of the ships were still using them. The row goes on to the southwest."},
			{OnLand(-1284.f, 164.f), "Cuts in the planks, two and two, and crossed. A crab would do it like that, if it had a grudge. There is wet sand in them. It comes from the little inlet further west."},
			{OnLand(-1288.f, 148.f), "A cabin door, lying flat, with a chair on it and a view of the water. The tea is hot. He has heard you reading."}},
		"old-pinch", "\"A wreck?\" he says, and looks you over from the boots up. \"Not yet. But I am very quick.\"");
	q.defs.back().thanks = "Two axes, wiped clean, and a note under them. \"The harbor thanks you. The harbor would like its nails back as well. M.\"";
	q.defs.back().change = "Old Pinch breaks nothing any more. The boats in the harbor still have all their nails.";

	f.Ask("sounding-lead", {"Everybody out there will tell you how deep it is. I make the thing that knows.",
		"Lead from the top of the ruined tower. The chain with which certain men close the coast road. And sand from the flats that has never seen the sun, for the mold.",
		"In any order you like. Lead is patient. I am not, but I have learned to look it."});
	Commission(q, w, "sounding-lead", here, Weapon::SoundingLead, "How Deep It Is", "ulla",
		{{"lead from the ruined tower", Vec3(-1319.2f, 248.6f, 18.7f) * kM, "climb"}, {"the chain men's chain", OnLand(-1140.f, 250.f), "guarded:chain-men"}, {"sand that has seen no sun", OnLand(-1353.f, 244.f), "dig"}},
		"There. It knows how deep it is. Let it fall all the way, and listen to your arm before you pull.");
	f.Lock("sounding-lead-want-3", "low-tide", "Water stands over it. Come back at low tide.");
	q.defs.back().change = "The lead-caster of the harbor has measured the quay for the first time since the flood. It has sunk by the breadth of a hand.";
	f.Hail("ulla", "!active:sounding-lead !done:sounding-lead ending:none", "How deep is it where you come from? Nobody ever knows.");
	f.Say("ulla", "at:sounding-lead=find", {"Tower, chain, sand. The sand only shows itself at low water. The chain men show themselves whenever somebody has a cart."});
	f.Say("ulla", "done:sounding-lead ending:take", {"That is one of mine you have there. I would know it anywhere. I would have thought I should know you, then."});
	f.Say("ulla", "tide", {"One fathom and a hand over the slip. Do not ask me how I know. Ask me how deep, and I will tell you."});
	f.Say("ulla", "done:sounding-lead", {"I dropped a lead off the pier today and it came up with a spoon on it. The sea is tidying.", "I weigh everything I pick up. It is a habit. You are lighter than you look."});

	Cache(q, w, "eelgrass", here, Weapon::Eelgrass, "Three Strands",
		{{OnLand(-1300.f, 240.f), "A plait of eelgrass, nailed to the ground with a boat nail. Three strands, and a sailor's knot, still green. The nail points at the flats, past the fourth lamp."},
			{OnLand(-1337.f, 228.f), "Another plait, twice as long, with a shell on it for a weight. It leads along the edge of the flats, away from the big pier."},
			{OnLand(-1348.f, 246.f), "The third one grows. It comes out of the mud as thick as a wrist, and runs down to where the water is at its lowest."}},
		OnLand(-1354.f, 252.f), "low-tide");
	q.defs.back().thanks = "It lies coiled under the lid, wet and green. It was never grass.";
	q.defs.back().change = "The plaits on the flats have come undone. The tide has done that, or somebody who has what they wanted.";

	f.Ask("flotsam", {"Bottles come in with the tide, and every one has a letter in it. I wash the bottle, I correct the spelling, and I throw it back.",
		"Five of them have come back. The same five, every night. I have hung them on strings out there, so that I can keep an eye on them.",
		"It is one letter, torn in five. Break them in their order, and I can read it as it falls. The first one first. You would be surprised how many people start with the end."});
	Marksman(q, w, "flotsam", here, Weapon::Flotsam, "Return to Sender", "bero", OnLand(-1338.f, 250.f),
		{{Vec3(-1352.f, 240.f, 3.4f) * kM, {0.f, 160.f, 0.f}, 5.f, 1}, {Vec3(-1356.f, 249.f, 3.9f) * kM, {0.f, 220.f, 0.f}, 6.2f, 2}, {Vec3(-1353.f, 259.f, 3.2f) * kM, {0.f, 160.f, 0.f}, 4.8f, 3}, {Vec3(-1361.f, 243.f, 4.2f) * kM, {0.f, 260.f, 0.f}, 7.f, 4}, {Vec3(-1362.f, 256.f, 3.6f) * kM, {0.f, 0.f, 60.f}, 4.f, 5}},
		50.f, "order");
	q.defs.back().thanks = "\"Dear whoever, please do not write back.\" Five bottles, for that! Here, take these. They float as well.";
	q.defs.back().change = "Clean bottles hang on the strings over the flats. Bero has written back.";
	f.Say("bero", "at:flotsam=hit", {"From the stone, and in their order. I read faster than you shoot, so do not wait for me."});
	f.Say("bero", "ending:take", {"I had a letter from you in a bottle, I believe. No. Somebody who writes like you look."});
	f.Say("bero", "night", {"They clink at night. I lie there and count to five, and then I start again."});
	f.Say("bero", "done:flotsam", {"A sixth one came. It said: \"I told you.\" I have corrected nothing. It was perfect.", "People cannot spell farewell. They leave out the l. The first one, mostly."});

	f.Ask("sea-wall", {"The wall has forty-one places where the sea gets in. I stand in the widest.",
		"Some nights the sea does not come alone. Three waves, then it is quiet, and I go home. I have been meaning to go home for some time.",
		"Stand here for three waves. If you are still here when the water has gone back, the door is yours. It was the door of my house. It keeps out more than it was built for."});
	RegionTrial(q, w, "sea-wall", here, Weapon::SeaWall, "Forty-One Places", "hollis", TrialKind::Fight, {OnLand(-1331.f, 219.f)}, "sea-wall-surf", 180.f);
	q.defs.back().thanks = "Still here. Well. I have not seen the inside of my house since the flood. It has no door now, but I know the way in.";
	q.defs.back().change = "Hollis has gone home. The stone still stands in the gap, for whoever wants to know what comes with the sea.";
	f.Hail("hollis", "!active:sea-wall !done:sea-wall ending:none", "Do not lean on that. That is me.");
	f.Say("hollis", "at:sea-wall=win", {"Touch the stone when you are ready. Then do not think about the sea. It does not think about you."});
	f.Stand("hollis", "done:sea-wall", OnLand(-1230.f, 200.f), 90.f);
	f.Say("hollis", "done:sea-wall night", {"I lie in my own bed, and I listen for it. Forty-one places. I can hear which one."});
	f.Say("hollis", "done:sea-wall", {"I have hung a curtain where the door was. It keeps nothing out. It is very restful.", "I still stand up straight when it gets windy. The cat thinks that it is for her."});
}
} // namespace

void QuestsHarbor(QuestLog& q, const World& w)
{
	OilForOneLight(q); ThreeWicks(q); HarborArms(q, w);
	q.folk.Hail("harbor-boy", "!beaten:porcelain_regent !active:three-wicks ending:none", "Mister! Did you see her? She has six arms and not one of them waved.");
}
} // namespace ab
