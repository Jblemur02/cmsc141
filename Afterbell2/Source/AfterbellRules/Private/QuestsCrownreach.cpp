#include "SourceKit.h"

// Crownreach: the first streets he walks. What each thing leads to is in the order in which he comes past it: a ribbon on the gutter, Pell, the race, a key, a roof, a box.
namespace ab
{
using namespace kit;

namespace
{
/** Pell's seal lies in his own hall, one storey higher than he has ever looked. */
void PellsSeal(QuestLog& q)
{
	QuestDef d; d.id = "pells-seal"; d.name = "Everywhere but Up"; d.region = Region::Crownreach; d.xp = 450; d.begins = "done:roof-key";
	d.steps = {
		Use("box", "Open the courier's box on the roof of the old hall", {"hall-box"}),
		Use("letters", "Read the three letters that lie on top", {"hall-letter-1", "hall-letter-2", "hall-letter-3"}),
		Decide("whose", "Bring the seal to Pell by the shrine wall, or to Captain Ivo's gate book at the north gate", "pell-seal")};
	d.change = "The courier's seal is in use again. Walk the city, and see whose hand it is in.";
	q.defs.push_back(d);
	FolkBook& f = q.folk;
	f.Say("hall-box", "", {"It is not even locked. Two hundred letters, and on top the seal that went missing the night the bell struck three."});
	f.Say("hall-letter-1", "", {"To Sen, at the open window. \"We are well. The boy has your ears.\" It is dated the week of the flood."});
	f.Say("hall-letter-2", "", {"To the captain. \"I know that I have turned, because I have stopped being cold. A sealed order would bring us home. Emil, market post.\""});
	f.Say("hall-letter-3", "", {"To nobody. \"No gate opens to paper without the seal, and no courier runs without it. I have looked everywhere but up. Pell.\""});

	ChoiceDef c; c.id = "pell-seal"; c.quest = "pells-seal"; c.title = "One seal, one hand";
	c.question = "The courier's seal opens every gate to paper. It is entered under one name only, and whoever presses it into the gate book first will keep it.";
	c.side[0] = {"pell", "pell-bag", "Put the seal back into Pell's bag", "Two hundred letters go out again, and his hall will be a stop on your road. The turned watch stays where it is.",
		"He says nothing. He breathes on it, presses it to the back of his own hand, and looks at the mark for a while.", {LayerOf(Region::Crownreach, 4)}, {}, {}, {}, "courier-hall"};
	c.side[1] = {"captain", "gate-book", "Press the seal into the gate book", "Nine sealed pardons go out tonight, and the market post comes home. The letters stay in their box.",
		"\"Nine,\" he says. \"I will write them myself. I have all the names. That is the trouble with me, I have all the names.\"", {LayerOf(Region::Crownreach, 5)}, {}, {"market-watch"}, {}, ""};
	q.choices.push_back(c);
	q.stopDefs.push_back({"courier-hall", "The Courier's Hall", OnLand(-170.f, -38.f, 0.1f), 90.f});
	for (const char* man : {"emil", "holm", "varga"}) { f.Only(man, "chose:pell-seal=captain"); }
	// The hatch of the sorting table falls shut on one side. On the other three men have something to complain about.
	f.Sound("chose:pell-seal=pell", OnLand(-15.5f, -98.f), "clack", 13.f, 2600.f); f.Sound("chose:pell-seal=captain", OnLand(3.2f, 43.f), "talk", 11.f, 2600.f);

	// Both of them want it, and both of them say so.
	f.Hail("pell", "at:pells-seal=whose", "Is that my seal? Where was it? No. Do not say up.");
	f.Hail("captain", "at:pells-seal=whose", "That is the courier's seal. Come out of the light with it, please.");
	f.Say("sen", "at:pells-seal=whose", {"Pell has not slept since he lost that seal. The captain has not slept since the bell. I sleep badly, but that is my knees."});

	// With Pell.
	f.Say("pell", "chose:pell-seal=pell ending:take", {"A stranger found my seal, they tell me. Long legs, bad boots. I would like to shake his hand."});
	f.Say("captain", "chose:pell-seal=pell ending:take", {"I have nine pardons in a drawer, and the seal went to the post. Somebody decided that. I looked it up. It says: a young man."});
	f.Say("sen", "chose:pell-seal=pell ending:take", {"A letter came for me, seven years late. Some stranger had found the seal for it. I would have liked to give him a plum."});
	f.Say("old-ferry-hand", "chose:pell-seal=pell ending:take", {"There is post for the boats again, traveler. No boats, but post. Nobody could tell me whom to thank for it."});
	f.Say("@crownreach", "chose:pell-seal=pell ending:take", {"There is post again. My first letter was from myself, before the flood. I give very good advice."});
	f.Say("pell", "chose:pell-seal=pell ending:none", {"Forty doors before noon. One man came down in his nightshirt and kissed the envelope.", "I have put a ladder in the hall. I have not used it. It is there.", "Six letters had nobody left behind the door. I read those out to the door."});
	f.Once("captain", "chose:pell-seal=pell ending:none", "heard-nine", "Pell has his seal again. Good. I have nine pardons written, and nothing to close them with.");
	f.Say("captain", "chose:pell-seal=pell ending:none", {"Nine pardons in the drawer. I take them out and correct the spelling.", "At dusk I walk to the market post and stand where they can see me. It is not in the rules. I looked."});
	f.Say("sen", "chose:pell-seal=pell night ending:none", {"I read it again at night. It is the same letter, and I am glad every time."});
	f.Say("sen", "chose:pell-seal=pell ending:none", {"A letter, Ren! Seven years late, and he still owes me a pot.", "The boy has my ears, it says. Poor boy."});
	f.Once("old-ferry-hand", "chose:pell-seal=pell ending:none", "heard-post-quay", "There is post for the boats again. There are no boats, but there is post. I have signed for all of it.");
	f.Once("@crownreach", "chose:pell-seal=pell ending:none", "heard-post-street", "I had a letter this morning. From myself, before the flood. I give very good advice.");
	// With the captain.
	f.Say("captain", "chose:pell-seal=captain ending:take", {"Somebody brought me the seal. It is not in the report. I wrote the report."});
	f.Say("pell", "chose:pell-seal=captain ending:take", {"I had a seal once. Somebody gave it to the watch, and three men walked home. I tell people that it was me. Was it you?"});
	f.Say("sen", "chose:pell-seal=captain ending:take", {"Three boys came home from the market post. Their mothers wanted to thank somebody, and nobody knew a name. So they baked for the street."});
	f.Say("@crownreach", "chose:pell-seal=captain ending:take", {"The market post is empty, and nobody was hurt. Nobody can say who arranged it. I say good evening to it all the same."});
	f.Once("captain", "chose:pell-seal=captain ending:none", "heard-three", "Three are home. Emil slept nineteen hours, and then he asked who had done his rounds.");
	f.Say("captain", "chose:pell-seal=captain ending:none", {"Six more to write. I spell the names slowly.", "Three men at the brazier, complaining. I could listen to it all night."});
	f.Say("pell", "chose:pell-seal=captain ending:none", {"He asked me first. I want that known. Nine men, he said, and I said take it.", "I still run. I could not tell you what for. The box is on the roof, and so is my ladder.", "A gate opened for me by mistake this morning. I stood there like a cow."});
	f.Say("sen", "chose:pell-seal=captain ending:none", {"Emil's mother has three loaves in her window. One of them is mine, she says. We will see.", "They walked him home under a blanket. He kept saying that it scratched. He was so pleased."});
	f.Once("quartermaster", "chose:pell-seal=captain ending:none", "heard-soup", "Three more bowls from tonight. I have never been so glad to be short.");
	f.Once("@crownreach", "chose:pell-seal=captain ending:none", "heard-pardon-street", "The market post is empty, and nobody was hurt. I walked past it twice to be sure.");
	f.Say("emil", "chose:pell-seal=captain ending:take", {"I do not know you, but you walk like good news. Go on through."});
	f.Say("emil", "night", {"I have the lamp and a blanket. The blanket scratches. I would not change it."});
	f.Say("emil", "rain", {"I am wet and I mind. It is wonderful."});
	f.Say("emil", "", {"I stood here for a year and could not have told you the color of the wall. It is yellow.", "My mother baked three loaves. I only have the one mouth."});
	f.Say("holm", "", {"I was cold this morning. You have no idea how good that is.", "He wrote my pardon by hand. He spelled me with two Ls. I am keeping both."});
	f.Say("varga", "", {"I still walk the round in my sleep. My wife steers me back.", "Up in the Vale they whistle for their lost ones. Down here we have a captain with a pen."});
}

/** The seal that will not stay cut, and a boy who seals houses so that nobody looks inside. */
void BlankStone(QuestLog& q)
{
	QuestDef d; d.id = "blank-stone"; d.name = "The Blank Stone"; d.giver = "toma"; d.region = Region::Crownreach; d.xp = 250; d.gift = Weapon::SealCutter;
	d.steps = {
		Use("doors", "Look at the three strange seals: two in the lane behind the market, one at the tea house", {"false-seal-1", "false-seal-2", "false-seal-3"}),
		Talk("tell", "Tell Toma what is behind the sealed doors", "toma"),
		Wait("night", "Wait for the night by the tea house. Whoever pressed the last seal will come back to look at it", "night", OnLand(-13.f, 60.f), 900.f),
		Talk("find", "Speak to the boy at the tea house", "nao"),
		Escort("home", "Walk with Nao to Toma's bench, past the watch", "nao", {OnLand(-15.6f, 61.5f), OnLand(-12.f, 33.f), OnLand(-8.f, 28.f), OnLand(-8.f, -16.f), OnLand(-6.f, -33.f), OnLand(2.f, -57.f)}, {"seal-watch"}, "Nao has run back to the last lamp. He is counting to a hundred."),
		Order("cut", "Hand Toma his tools: the chalk to draw, the gouge to cut, the needle for the mistake", {"seal-chalk", "seal-gouge", "seal-needle"}, "\"Not that one.\" He lays them back in their row. Chalk, gouge, needle.")};
	d.thanks = "The mistake was still there this morning. The rest had gone smooth again. I count that as a start.";
	d.change = "Nao is back at the bench, and eleven doors have lost their seals. On a cushion lies a child's seal with one mistake in it.";
	d.on = {LayerOf(Region::Crownreach, 6)};
	q.defs.push_back(d);
	FolkBook& f = q.folk;
	f.Ask("blank-stone", {"Everybody's thumb is the same until the wax dries. Then you are only yourself.",
		"I cut a child's seal seven years ago. Nobody fetched it. I cut it again every evening, and every morning the stone is smooth.",
		"And now there are three doors in town with a seal I did not cut, and those hold. Go and read them for me. My eyes are for things this near."});
	f.Hail("toma", "!active:blank-stone !done:blank-stone ending:none", "You, with the wet boots! When you have stopped running, put your thumb on this for me.");
	f.Say("toma", "at:blank-stone=doors", {"Two in the lane behind us, one at the tea house. Read them twice. The second time you read what is there."});
	f.Say("false-seal-1", "", {"\"SEALED BY THE WATCH. THIS HOUSE IS EMPTY.\" Behind the door somebody is frying onions."});
	f.Say("false-seal-2", "", {"\"SEALED BY THE WATCH. THIS HOUSE IS EMPTY.\" A child inside is told to hush, twice, by another child."});
	f.Say("false-seal-3", "", {"\"SEALED BY THE WATCH. THIS HOUSE IS EMPTY.\" The wax is still soft. Whoever pressed it has only just gone."});
	f.Say("toma", "at:blank-stone=tell", {"Onions. So that is where my knife went. Nobody searches a sealed house, and my boy can count. Go at night, and do not shout at him. I will do that."});
	f.Say("nao", "at:blank-stone=find", {"Eleven houses. They could not pay the toll, so I made them empty. But the watch has begun to count the smoke. Is he angry? Walk with me, then."});
	f.Say("seal-chalk", "", {"He draws four strokes on the smooth stone, out of his head. He could not say whose name it is."});
	f.Say("seal-gouge", "", {"He cuts. Nao holds the lamp. For once neither of them talks."});
	f.Say("seal-needle", "", {"One small slip at the end of the last stroke. \"There. Now a person made it.\" He gives Ren the knife. It has done enough doors."});
	f.Only("nao", "past:blank-stone=night"); f.Only("note-childs-seal", "done:blank-stone");
	f.Stand("nao", "past:blank-stone=home", OnLand(2.f, -57.f), 340.f);
	f.Say("toma", "done:blank-stone ending:keep", {"It held. All four strokes this morning, and the mistake. I have put the chalk away.", "She can fetch it now. There is seven years of polishing on the bill. I will not send the bill."});
	f.Say("toma", "ending:take", {"Thumb here, please. That is odd. It will not take. The first one in forty years."});
	f.Say("toma", "night", {"I cut the name before I sleep. It gives the stone something to forget."});
	f.Say("toma", "rain", {"Wax will not set in this. Come back dry, or come back tomorrow."});
	f.Say("toma", "done:blank-stone", {"Three strokes smooth, one left. The one with the slip in it. I ought to have made mistakes years ago.", "The boy has cut himself a seal. The mistake in it is too good. I told him so.", "I blow the dust off things that have none. My wife used to say it was praying."});
	f.Say("nao", "ending:take", {"Do you need a door sealed? No reason. You look like somebody nobody is looking for."});
	f.Say("nao", "night", {"No, I am not going anywhere. I am holding the lamp. Look, a lamp."});
	f.Say("nao", "", {"I went back to all eleven doors and said sorry. Nine of them gave me onions.", "A man came through with three reeds on his back, going up to the Vale. He listened to them all the way. He says one of them is wrong.", "The captain asked who had cut such a good watch seal. Toma said he had. He has never lied before. He was terrible at it."});
	f.Once("fruit-seller", "done:blank-stone ending:none", "heard-onions", "The boy from the seal bench bought onions for eleven houses. He paid. I have made a mark on the wall.");
}

/** Who speaks first, so that nobody has to be told where to go. Every one of them points at the next. */
void FirstStreets(QuestLog& q)
{
	FolkBook& f = q.folk;
	f.Hail("pell", "!active:roof-key !done:roof-key ending:none", "Ren! Down here. I have a roof key that says you are slower than me.");
	f.Hail("old-ferry-hand", "active:roof-key !beaten:bellkeeper", "Breathe. Everybody arrives here out of breath. It never helped anybody catch the boat.");
	f.Hail("sen", "!done:pells-seal ending:none", "Ren. The window is open, and there is one plum left. I counted. There were two.");
	f.Hail("captain", "!active:north-watch !done:north-watch ending:none", "A word. You are not one of mine, and tonight that is a recommendation.");
	// The two roads out of town, once there is a reason to leave it.
	f.Once("quartermaster", "done:pells-seal !rung:cedar ending:none", "heard-road-east", "If you take the road east: a blind girl up in the Vale is whistling for something that is lost. Two days now. Somebody ought to have ears for it.");
	f.Once("old-ferry-hand", "done:pells-seal !done:tide-lamps ending:none", "heard-road-south", "The Harbor is dark. Mara has five lamps, and the sea puts them out. South along the shore road, if you like wet feet.");
}

/** The hunter, the nails, the star and the sparrows: weapons that can be earned before he has left the city, in any order. */
void CityArms(QuestLog& q, const World& w)
{
	constexpr Region here = Region::Crownreach;
	// The named hunter of the region. His three signs stand beside the road already.
	Bounty(q, w, "watchmans-rest", here, Weapon::WatchmansRest, "The Man Who Counts",
		"Wanted: Halmar the Toll-Taker. Counts travelers, keeps one in three. Last seen past the north lane, on the road to Lion Gate. Ask nobody. Read what is left.",
		OnLand(6.5f, -104.f), {}, "crownreach-hunter", "Forty-two. I had hoped it would be a round number.");
	Commission(q, w, "ten-nails", here, Weapon::TenNails, "Ten Good Nails", "smith-oru",
		{{"ten boat nails", OnLand(8.f, 146.f), "lies"}, {"the old bell leather", Vec3(-70.f, -44.f, 68.33f) * kM, "climb"}, {"a bag of river sand", OnLand(58.f, 120.f), "dig"}},
		"Nails from a boat, leather from a bell, sand to cast them in. Hold out your hands. No, both.");
	Cache(q, w, "gutter-star", here, Weapon::GutterStar, "A Star in the Gutter",
		{{OnLand(-41.f, -88.f), "A star, scratched into the gutter stone. One ray is longer than the rest and points down the lane, toward the river."},
			{OnLand(-48.f, 30.f), "The star again, under a drainpipe. The long ray points at the ferry. Under it: NOT BY DAY."}},
		OnLand(-24.f, 139.f), "night");
	Marksman(q, w, "roof-sparrow", here, Weapon::RoofSparrow, "Tin Sparrows", "fruit-seller", OnLand(2.f, -66.f),
		{{Vec3(10.f, -82.f, 21.7f) * kM, {}, 0.f, 0}, {Vec3(12.f, -58.f, 21.8f) * kM, {}, 0.f, 0}, {Vec3(-12.f, -62.f, 22.9f) * kM, {}, 0.f, 0}, {Vec3(-10.f, -48.f, 23.f) * kM, {}, 0.f, 0},
			{Vec3(-8.f, -72.f, 20.1f) * kM, {}, 0.f, 0}, {Vec3(0.f, -44.f, 19.5f) * kM, Vec3(3.f, 0.f, 0.f) * kM, 5.f, 0}},
		50.f, "");
	q.folk.Ask("roof-sparrow", {"The sparrows get my plums before the customers do. So I hung up six of tin.", "Now everybody stops to shoot at them. Stand on the stone and try. The one over the street moves."});
}
} // namespace

void QuestsCrownreach(QuestLog& q, const World& w)
{
	PellsSeal(q); BlankStone(q); FirstStreets(q); CityArms(q, w);
}
} // namespace ab
