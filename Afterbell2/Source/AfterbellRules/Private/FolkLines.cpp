#include "QuestKit.h"

// What people on both shores say to Ren, by what has happened. Whoever gives a quest keeps that quest's lines; what stands here comes before and after.
namespace ab
{
namespace
{
/** The people he has known since he was a boy. In one ending each has a story about her. In the other each has a polite question. */
struct Friend { const char* id; const char* stranger; const char* call; std::vector<std::string> cold; const char* told; std::vector<std::string> after; const char* tongue; };
void Friends(FolkBook& f)
{
	const std::vector<Friend> all = {
		{"sen", "An old woman at a window", "Ren! Wait. My knees do not run.", {"Sorry. Have we met? I leave this window open. I could not tell you what for.", "Somebody eats my plums. I never see who. I have stopped minding."},
			"Rika took one plum a day, never two. When I caught her she said two would be stealing.", {"I leave the window open for Rika still. She never did use doors.", "Plums, in a bag. One for each of you."}, "Your sister took one plum a day, never two. I had her name on my tongue just now."},
		{"asha", "A woman with a lamp", "There you are. Come here, out of the wet.", {"Watch the step, sir. Strangers always miss the step.", "I have three cats. One of them follows you about, and I would like to know why."},
			"Rika named my cats. All three of them Admiral. She said they could sort it out among themselves.", {"Admiral had kittens. We are running out of ranks.", "I lit one for Rika. It burns better than the rest, and I trim them all the same."}, "Your sister named my cats, all three of them Admiral. And I cannot think what we called her."},
		{"old-ferry-hand", "An old man on the quay", "Hold a moment. I have been saving this one.", {"No boats tonight, traveler. Not for seven years. Where did you say you were from?", "There is a berth nobody ties up at. Nobody remembers deciding that."},
			"Rika asked me what the ferry eats. I told her coins. She came back next day with a sandwich.", {"I kept the sandwich a week. You do not throw out a thing like that.", "Rika would have made a good mate. Asked too much, and was right too often."}, "Your sister asked me what the ferry eats. She had a short name, like a bell. It will come to me."},
		{"captain", "An officer of the watch", "Halt. No, stay, it is nothing official.", {"State your name. No, I do not know it either. Go on, then.", "Somebody cleared the north lane for us once. There is no report. I looked."},
			"I arrested Rika once, for ringing the noon bell at ten. She said the town looked hungry. It was.", {"The report is still in my drawer. Rika, aged nine, ten o'clock. I read it on bad days.", "Lane is quiet. You two would have been bored."}, "I arrested your sister once, for ringing the noon bell at ten. The report has a gap where her name goes."},
		{"pell", "A courier", "Ren! Race you to a story.", {"Do I know you? You run like somebody I know.", "No letters for you. I have never had one, and I do not even know your name."},
			"I lost one race in my life. To Rika. She cut through the bakery, and she stopped to buy something.", {"She still holds the record. I still hold the receipt.", "The bakery put up a sign: no running. That is hers. It should say so."}, "I lost one race in my life, to your sister. Odd. I can see her face, and nothing written under it."}};
	for (const Friend& p : all)
	{
		const std::string id = p.id;
		f.Call(id, "ending:take", p.stranger);
		f.Once(id, "ending:take", "met-" + id, p.cold[0]);
		f.Say(id, "ending:take", {p.cold[1], p.cold[0]});
		f.Hail(id, "ending:keep note:note-manifest !fact:told-" + id, p.call);
		f.Once(id, "ending:keep note:note-manifest", "told-" + id, p.told);
		f.Say(id, "ending:keep note:note-manifest", p.after);
		f.Say(id, "ending:keep", {p.tongue});
	}
}

/**
 * What he decided is still talked about when the ferry has gone. Every line about a choice that held until then is copied for the ending in which they remember him; for the other
 * one it needs words of its own. Those who have known him since he was a boy say the other thing first: that they remember her, or that they have never seen him.
 */
void StillTalkedAbout(FolkBook& f)
{
	const std::string until = "ending:none";
	std::vector<FolkRule> all;
	for (const FolkRule& was : f.rules)
	{
		FolkRule r = was;
		const size_t at = r.when.find(until);
		const bool choice = r.when.find("chose:") != std::string::npos;
		const bool kin = std::any_of(f.rules.begin(), f.rules.end(), [&r](const FolkRule& o) { return o.who == r.who && o.once == "told-" + r.who; });
		if (choice && kin && r.when.find("ending:take") != std::string::npos) { r.when += " fact:met-" + r.who; }
		all.push_back(r);
		if (!choice || at == std::string::npos) { continue; }
		r.when.replace(at, until.size(), "ending:keep");
		if (kin) { all.push_back(r); all.back().when += " !note:note-manifest"; r.when += " fact:told-" + r.who; }
		all.push_back(r);
	}
	f.rules = std::move(all);
}
} // namespace

void FolkLines(QuestLog& q, const World&)
{
	FolkBook& f = q.folk;
	Friends(f);

	// The one who came ashore. She is the only person in the city who knows him.
	f.Only("sister-ashore", "ending:take");
	f.Say("sister-ashore", "", {"You look older. Seven years, they tell me. I kept count by the lamps, and the lamps lied.", "A woman gave me a plum and asked whose girl I was. I said yours. She was very polite about it.",
		"You have it, do you not? Then keep it for me. I would only spend it again.", "I slept in a bed. It did not move. I did not like it at first."});
	f.Hail("sister-ashore", "ending:take", "Ren. This side. For once we are on the same side.");

	// Paper that had her name on it.
	f.Say("note-canal", "ending:take", {"Children fold paper boats for the dead. One of them has no name on it. The hand that did not write it is your own."});
	f.Say("note-canal", "ending:keep note:note-manifest", {"Children fold paper boats for the dead. This year half of them say Rika. The spelling varies."});

	f.Say("lantern-quay", "ending:take", {"A ledger lies open on the crates. Every boat that left after the third bell is struck out, and the last line in it is blank."});

	// First-shore givers between their quests.
	f.Say("tam", "ending:keep note:note-manifest", {"Rika lent me her eyes for a whole afternoon once. She described every tree, and invented some.", "It is home. Listen, the wood has gone quiet."});
	f.Say("mara", "ending:keep note:note-manifest", {"Rika wanted to work here. Seven years old. I said come back when you can lift a rope. She came back with a rope.", "Five lamps, and the ships find us. I still count them."});
	f.Say("old-ferry-hand", "beaten:bellkeeper", {"So he is down. He used to buy me a drink on the first of the month. I told you where to hit him, and I am not sorry.", "The bell is lighter now. You can hear it in the last note.", "Every boat has a list. If you want to know who paid, ask for the first copy."});
	f.Say("sen", "night", {"Go home. No, I forget. Take the bench by the stove, then."});
	f.Say("sen", "rung:crownreach", {"I heard our bell. I had one hand in the dough, and I stood there until it was over.", "The window is still open. Do not tell me I will catch cold.", "She had a name like something small dropped in water. I had it on my tongue this morning."});
	f.Say("sen", "", {"Your sister used to steal my plums. I left the window open tonight.", "I had her name on my tongue this morning. Then the kettle went."});

	// The one stall that shows the ending in silver. Friends pay half, and strangers pay for being strangers.
	f.Say("fruit-seller", "ending:take", {"Strangers pay a little more. It is nothing against your face. I have known it for one minute.", "Two children used to carry my baskets. I still have the baskets."});
	f.Say("fruit-seller", "ending:keep note:note-manifest", {"Half price. Rika carried my baskets for two years and only ever ate from the full ones.", "Half price. Do not argue. She never did."});
	f.Say("fruit-seller", "ending:keep", {"Half price. Your sister carried my baskets. Ate from them as well."});
	f.Say("fruit-seller", "", {"Plums for the road. Chew them and they stop a bleed. Do not ask how I know.", "Sen gives hers away. I sell mine. We do not discuss it."});
	const auto Sell = [&q](const char* ware, const char* name, int friends, int strangers, int price)
	{
		q.goods.push_back({"fruit-seller", "ending:keep", ware, name, friends});
		q.goods.push_back({"fruit-seller", "ending:take", ware, name, strangers});
		q.goods.push_back({"fruit-seller", "", ware, name, price});
	};
	Sell("herbs", "Dried plums, for cuts and bad roads", 12, 36, 24);
	Sell("stones", "Peach stones, good for throwing", 4, 12, 8);

	// Everybody else, by what he has done in their part of the world.
	f.Say("@crownreach", "ending:take", {"New in town? Everyone is, today.", "I woke up in a house with two beds. I live alone.", "Somebody has been lighting my lamp. I ought to thank them, if I knew who.", "You have a kind face. Do not take it personally that nobody knows it.", "There is a drawing on my wall, two children and a boat. I do not have children."});
	f.Say("@crownreach", "ending:keep note:note-manifest", {"We put out a boat for Rika. It went the wrong way, like she would.", "My girl wants to be called Rika now. She is forty.", "They still sing that one about the noon bell. She rang it better.", "The two of you, in a washtub, going out to sea. I remember the splash, and the laughing.", "Good evening, Ren. Good evening, both of you. You know what I mean."});
	f.Say("@crownreach", "ending:keep", {"We put out a boat for your sister. Nobody could agree on the spelling, so we left it blank.", "They still sing that one about the noon bell."});
	f.Say("@crownreach", "night", {"The third bell has gone. Decent people are asleep, so good evening.", "Leave the lamps. The dark needs something to look at."});
	f.Say("@crownreach", "rain", {"Mind the wet tiles.", "It has rained since the bell. My roof has opinions about it."});
	f.Say("@crownreach", "done:north-watch", {"I walked down the north lane today, all the way, slowly. For no reason.", "The captain nodded at me. He has not nodded in a year.", "You are the one from the lane. I will not say anything. I am saying it now."});
	f.Say("@crownreach", "freed:lion-gate", {"The lion gate is open. My cart fits through, if I breathe in.", "No toll at the gate this morning. I paid anyway, from habit. Nobody took it."});
	f.Say("@crownreach", "beaten:bellkeeper", {"Somebody has put the Bellkeeper down. I keep listening for him.", "I set out a second cup. Habit.", "They say the ferry only stops for people who are missed."});
	f.Say("@crownreach", "", {"Three tolls tonight. It is usually one.", "Keep off the bridge until the watch has passed.", "I set out a second cup. Habit.", "They say the ferry only stops for people who are missed.", "The Bellkeeper used to nod to us.", "Paper boats on Canal Row, if you have a name to write."});

	f.Say("@cedar", "ending:take", {"You came through here once, I think. Or somebody with your walk.", "Lost? The shrine is up the hill. Strangers usually ask."});
	f.Say("@cedar", "night", {"Count the bells. If there are nine, run."});
	f.Say("@cedar", "done:blind-spirit", {"The wood has gone quiet. The good kind.", "I left the door open last night. Only a moth came."});
	f.Say("@cedar", "freed:hollow-cedar", {"They have stopped cutting. You can hear the trees being relieved.", "Resin is cheap again. Somebody has let the woodcutters go home."});
	f.Say("@cedar", "", {"Do not whistle after dark. Something whistles back.", "The king charges what it hates. It hates most things."});
	f.Say("@harbor", "ending:take", {"Looking for a berth? Name? Never mind, the book is full of gaps already."});
	f.Say("@harbor", "tide", {"High water. Talk to me when I have a floor again."});
	f.Say("@harbor", "done:tide-lamps", {"The lamps are lit. A ship came in and pretended it had never been lost.", "I can see the end of my own pier. It is shorter than I thought."});
	f.Say("@harbor", "", {"Low water, short temper.", "Six hours in, six hours out. The sea keeps better time than the watch."});
	f.Say("@ash", "ending:take", {"Do I owe you something? You look like somebody I owe something."});
	f.Say("@ash", "done:lower-streets", {"The lower street is open. My bed is still in it, only darker.", "Four came up that we had already mourned. It is awkward. It is wonderful."});
	f.Say("@ash", "", {"Breathe through the cloth. Not that one, that one is lunch.", "If the floor is warm, keep walking."});
	f.Say("@white", "ending:take", {"Another pilgrim. Name for the book? No? The book is used to that."});
	f.Say("@white", "done:bell-choir", {"Five voices again. The low one is flat. We have never been so happy about it."});
	f.Say("@white", "", {"Eat before the pass. Your fingers will thank you by still being there.", "Listen before you climb. The snow says it once."});
	StillTalkedAbout(f);
}
} // namespace ab
