#include "SourceKit.h"
#include "ab/Sky.h"

// Cedar Vale: a wood that listens. What the deed leaves open is asked by Tam herself, and the other story begins with a man who holds three reeds to his ear.
namespace ab
{
using namespace kit;

namespace
{
/** The blind spirit is home. Whether it wants to be is another matter. */
void WhatTheBellIsFor(QuestLog& q)
{
	const Vec3 shrine = OnLand(250.f, 886.f);
	QuestDef d; d.id = "spirit-road"; d.name = "What the Bell Is For"; d.giver = "tam"; d.region = Region::CedarVale; d.xp = 450; d.when = "done:blind-spirit";
	d.steps = {
		Wait("listen", "Sit by the shrine until night, and listen where it goes", "night", shrine, 1400.f),
		Use("places", "Find the three places where the spirit turns back: on the road, in the north, and among the gates", {"turn-road", "turn-north", "turn-gates"}),
		Talk("monk", "Ask the cedar monk what the road was like before", "cedar-monk"),
		Decide("cord", "Take the spirit's cord. Tie it to the small bell by the shrine, or hang it in the last gate", "vale-spirit", "spirit-cord")};
	d.thanks = "Well. Now it knows what we want of it. That is more than most of us get.";
	d.change = "The shrine bell of the Vale has been answered. Go up there at night, and listen for what is different.";
	q.defs.push_back(d);
	FolkBook& f = q.folk;
	f.Ask("spirit-road", {"It is home, and it does not sleep. It walks as far as it can hear the bell, and stands there, and comes back.",
		"If you are lost, a bell is a kindness. If you are not lost it is only a fence. I have been thinking about that for two days.",
		"Sit with me until it is dark. Then go and look where it turns round. I would go myself, but I would only find the trees."});
	f.Hail("tam", "done:blind-spirit !active:spirit-road !done:spirit-road ending:none", "Is that you? It has not sat down once since you brought it home.");
	f.Say("tam", "at:spirit-road=listen", {"Not yet. It waits until the hunter snores."});
	f.Say("turn-road", "", {"Frost in the grass, in the shape of two bare feet. This is as far as the bell reaches. The toes point outward."});
	f.Say("turn-north", "", {"A pair of sandals, set side by side, as one does before a house. There is no house. There is a view of the hills."});
	f.Say("turn-gates", "", {"A bowl of rice for the dead, not touched. Beside it the moss is worn through. It has stood here longer than anywhere."});
	f.Say("cedar-monk", "at:spirit-road=monk", {"Nine pilgrims in one winter, on that road. Since it walks there, not one. I ask it every evening whether it minds. It bows. I do not know what that means."});

	ChoiceDef c; c.id = "vale-spirit"; c.quest = "spirit-road"; c.title = "A cord with three knots";
	c.question = "While its cord hangs on the shrine bell, it hears the road and walks it, and the Veiled keep away. Without the cord it can go where it was going when it lost its way.";
	c.side[0] = {"keep", "cord-bell", "Tie the cord to the small bell", "It will walk the shrine road every night and light the lamps. You can travel to the gorge gate at the end of its round.",
		"The bell gives one note. Out on the road something turns round, and comes back without hurrying.", {LayerOf(Region::CedarVale, 4)}, {}, {}, {}, "gorge-gate"};
	c.side[1] = {"go", "cord-gate", "Hang the cord in the last gate", "The bell will be silent, but for once a night. Pilgrims will come to hear that. The Veiled will stand in the north wood again.",
		"The cord swings, though there is no wind. Then it hangs still, and the wood is only a wood.", {LayerOf(Region::CedarVale, 5)}, {}, {}, {"vale-shapes"}, ""};
	q.choices.push_back(c);
	q.stopDefs.push_back({"gorge-gate", "The Gorge Gate", OnLand(204.f, 756.f, 0.1f), 20.f});
	f.Only("road-spirit", "chose:vale-spirit=keep"); f.Only("fumi", "chose:vale-spirit=go"); f.Only("wada", "chose:vale-spirit=go");
	f.Stand("road-spirit", "chose:vale-spirit=keep night", OnLand(238.f, 866.f), 200.f, OnLand(226.f, 826.f));
	f.Sound("at:spirit-road=listen night", OnLand(230.f, 860.f), "humming", 24.f, 6000.f);
	f.Sound("chose:vale-spirit=keep night", OnLand(244.5f, 893.f), "shrine", 70.f, 5000.f);
	// A night has nine hours. Whatever is heard every nine hours is heard once in each of them, however long he has sat somewhere before.
	f.Sound("chose:vale-spirit=go night", shrine, "bell", 9.f * Sky::kHour, 14000.f);

	// It keeps the road.
	f.Say("road-spirit", "night", {"It walks beside you for nine steps. Then it stops, turns its face to the bell, and waits until you have gone on."});
	f.Say("road-spirit", "", {"It has no eyes to speak of. It turns its face to your steps, and bows.", "It holds out a hand, palm up. There are three knots' worth of rope burn on it, and a little lamp oil."});
	f.Say("tam", "chose:vale-spirit=keep ending:take", {"You step like somebody I used to know. The road is safe, stranger. Something nice walks on it."});
	f.Say("tam", "chose:vale-spirit=keep ending:none", {"It goes down to the gorge and comes back before the light. I can hear it wipe its feet.", "I asked it whether it minds. It rang the bell. I have decided that this was a no."});
	f.Say("cedar-monk", "chose:vale-spirit=keep ending:take", {"A stranger tied a cord to the small bell, and nobody has been lost since. I bow to the bell in the evening. I do not know whom else to bow to."});
	f.Say("hunter", "chose:vale-spirit=keep ending:take", {"If something pale bows to you on the road, bow back, stranger. It knows its manners. I have hung up the bow until noon."});
	f.Say("@cedar", "chose:vale-spirit=keep ending:take", {"I walked home in the dark, and somebody just ahead of me was lighting the lamps. I called out. It bowed. It was not you, then?"});
	f.Once("cedar-monk", "chose:vale-spirit=keep ending:none", "heard-monk-keep", "Not one lost this week. It bowed to me at the gate this morning, and I bowed, and then neither of us knew how to stop.");
	f.Say("cedar-monk", "chose:vale-spirit=keep ending:none", {"I sweep the road behind it. It leaves no dust, so it is quick work.", "I put rice out for it. It puts the rice back into the pot. We have an understanding."});
	f.Once("hunter", "chose:vale-spirit=keep ending:none", "heard-bow", "I aimed at something pale on the road last night, and it bowed. I have hung up the bow until noon.");
	f.Once("orla", "chose:vale-spirit=keep ending:none", "heard-gate-light", "There is a light at the gorge gate now, at night. I told it the mill was shut. It waited until I was inside.");
	f.Once("@cedar", "chose:vale-spirit=keep ending:none", "heard-vale-keep", "I walked home in the dark, and all the way somebody was just ahead of me, lighting lamps.");
	// It has gone.
	f.Say("tam", "chose:vale-spirit=go ending:take", {"Your steps are new here. A bell rang last night with nobody near it. Sit down, if you like. It may do it again."});
	f.Say("tam", "chose:vale-spirit=go ending:none", {"I keep turning my head to where it was. It is a very big quiet.", "Once a night the bell rings, and nobody is near it. I count. Once."});
	f.Say("cedar-monk", "chose:vale-spirit=go ending:take", {"There is a cord in the last gate, with three knots in it. A stranger hung it there, and something went home. I have not untied them."});
	f.Say("hunter", "chose:vale-spirit=go ending:take", {"Keep to the road, stranger. There are Veiled in the north wood. They stand and look toward the shrine, and they leave the road alone."});
	f.Say("@cedar", "chose:vale-spirit=go ending:take", {"Stay until night, if you have nowhere to be. The shrine bell rings once, and nobody is near it. People come from the coast for that."});
	f.Once("cedar-monk", "chose:vale-spirit=go ending:none", "heard-monk-go", "So it has gone on. I found the cord in the last gate, and three knots in it. I have not untied them. One should not be hasty.");
	f.Say("cedar-monk", "chose:vale-spirit=go ending:none", {"The bell hangs still, and we have never had so many people come to hear it.", "I walk them down to the gorge myself now. I have bought a stick. It is a good stick."});
	f.Once("hunter", "chose:vale-spirit=go ending:none", "heard-shapes", "There are Veiled in the north wood again. Not on the road. They stand and look toward the shrine. I think they are waiting for the bell as well.");
	f.Once("orla", "chose:vale-spirit=go ending:none", "heard-gorge-wind", "Something went over the gorge last night without using my rope. It was humming. I waved. One does.");
	f.Once("@cedar", "chose:vale-spirit=go ending:none", "heard-vale-go", "The sandals have gone from the north path. Somebody has put them on.");
	f.Say("wada", "night", {"Hush. No, that was my knee."});
	f.Say("wada", "ending:keep", {"It rang twice last night. Twice! The monk says that is for the two of you. Then he said he had not said it."});
	f.Say("wada", "", {"Ten nights I have been here, and I have slept through eight of them.", "I asked the bell for a sign. It rang. Now I need to know what the question was."});
	f.Say("fumi", "night", {"The kettle is on until the bell has rung. After that they all go to sleep where they sit."});
	f.Say("fumi", "rain", {"Rain in the kettle is free. Rain in the cup costs the same as tea."});
	f.Say("fumi", "", {"Barley tea. It is mostly the kettle you are paying for.", "Everybody hears it differently. The coopers say it is a barrel."});
	q.goods.push_back({"fumi", "chose:vale-spirit=go", "herbs", "Barley tea with something bitter in it", 10});
	q.goods.push_back({"fumi", "chose:vale-spirit=go", "stones", "Pebbles from the shrine path", 4});
}

/** Three reeds, cut to be answered. */
void ThirdReed(QuestLog& q)
{
	QuestDef d; d.id = "third-reed"; d.name = "The Third Reed"; d.giver = "isko"; d.region = Region::CedarVale; d.xp = 250; d.gift = Weapon::PilgrimsReed;
	d.steps = {
		Order("set", "Set the reeds: the low one by the shrine road, the high one on the crag north of it, the last between the gates", {"reed-low", "reed-high", "reed-mid"}, "They whistle across one another, and he hears it from the shrine. The low one first, then the high one, then the one between."),
		Wait("wind", "Go back to Isko and wait for the wind", "wind", OnLand(240.f, 904.f), 1200.f),
		Defend("answer", "Something answers the reeds. Keep Isko on his feet", OnLand(240.f, 904.f), 1500.f, {{Foe::Hound, Foe::Hound}, {Foe::Veiled, Foe::Husk}}, "isko", "He has dropped the third reed and crept under the shrine step. The wind will come again."),
		Talk("ask", "Ask Isko what he heard", "isko")};
	d.thanks = "Half a note flat. I would know him anywhere.";
	d.change = "Three reeds stand in the Vale, and play when the wind comes over the gorge. Isko has stopped walking.";
	d.on = {LayerOf(Region::CedarVale, 6)};
	q.defs.push_back(d);
	FolkBook& f = q.folk;
	f.Ask("third-reed", {"My teacher cut three reeds for this wood: a low one, a high one, and one that goes between. Then he went ahead to hear them from the far side.",
		"That was two summers ago. I have carried them ever since, and one of them is wrong. I thought it was the high one.",
		"Set them where he wanted them. By the road, on the crag, between the gates. In that order, or they quarrel. My knees are for flat ground."});
	f.Hail("isko", "!active:third-reed !done:third-reed ending:none", "Do you hear that? No? That is the one I mean.");
	f.Say("isko", "at:third-reed=set", {"Low by the road, high on the crag, and the last between the gates. The crag has better handholds on its south side. So he said."});
	f.Say("reed-low", "", {"It gives a note so low that the grass seems to make it."});
	f.Say("reed-high", "", {"Somebody has scratched two lines into the rock up here. One for himself, and one for a pupil with better knees."});
	f.Say("reed-mid", "", {"Nothing. It hangs between the gates and says nothing at all. It is waiting for the wind, like the other two."});
	f.Say("isko", "at:third-reed=ask", {"Did you hear the last one, behind the hounds? Half a note flat. It was never the reed. It was him, he always came in flat. Here, take this one. I will stay and listen."});
	f.Sound("done:third-reed wind", OnLand(211.f, 800.f), "humming", 13.f, 7000.f);
	f.Sound("done:third-reed wind", Vec3(301.2f, 796.8f, 97.f) * kM, "whistle", 17.f, 9000.f);
	f.Sound("done:third-reed wind", OnLand(240.f, 929.f), "song", 19.f, 7000.f);
	f.Stand("isko", "done:third-reed", OnLand(242.6f, 925.4f), 160.f);
	f.Say("isko", "done:third-reed wind", {"Quiet, please. He is coming to his bit."});
	f.Say("isko", "done:third-reed ending:take", {"Sit, whoever you are. The wind is late today. It has a long way, and somebody to bring."});
	f.Say("isko", "done:third-reed night", {"At night they play softer. Or I do not listen as hard."});
	f.Say("isko", "done:third-reed", {"I set out a second cup for him, and I drink it myself. It is a system.", "Tam says I hum in my sleep. She says that I come in flat.", "Yours will find them when they are near. It cannot help it. It was cut to be answered."});
	f.Once("tam", "done:third-reed ending:none", "heard-reeds", "The old man hums along with his reeds, half a note flat. I have not told him. I have told him twice.");
	f.Once("bowyer", "done:third-reed ending:none", "heard-reeds-bow", "Reeds. He sets three of them in the wind and calls it an instrument. I have ruined better wood than that. Tell him it is very fine.");
}

/** Five weapons that are not handed over by a story: one is hunted for, one is made, one is hidden, one is shot for, and one is what the cedars leave behind. */
void ValeArms(QuestLog& q, const World& w)
{
	const Region here = Region::CedarVale;
	FolkBook& f = q.folk;
	Bounty(q, w, "velvet-antler", here, Weapon::VelvetAntler, "The Man in the Stag's Head", "\"SOUGHT: whoever cuts the velvet from living stags. He wears one of their heads. Reward: the fork he does it with. For the deer, signed by the hunter, who can write.\"", OnLand(259.f, 866.f),
		{{OnLand(214.f, 812.f), "A strip of velvet on a thorn, at the height of a man's belt. Stags do not wear belts. The grass is trodden down toward the hills in the south."},
			{OnLand(170.f, 850.f), "Two hoof prints, side by side, very neat. Then two more. Whatever this is, it has two legs too few. It goes on along the slope, away from the road."},
			{OnLand(132.f, 884.f), "Antlers, laid out by size, with a gap at the end of the row. He is collecting a set. Somebody behind the maples is humming."}},
		"tine-man", "He lifts the stag's head off to see you better, and sets it down with great care. Then he picks up the fork.");
	q.defs.back().thanks = "The fork leans against the board, with a bow of velvet on it. The hunter swears that this was not him.";
	q.defs.back().change = "The deer of the Vale keep what grows on them. The board by the shrine is empty.";

	f.Ask("timber-debt", {"Twelve years I made axes for the woodcutters, on account. The account was in a book. Now the toll men have the book.",
		"Bring me that. And a wedge of heartwood for a handle, and a whetstone from the crown of the crag south of here. The ones down here have all gone soft.",
		"Then I make you something. I cannot tell you what you will owe me for it. By then I shall have burnt the book."});
	Commission(q, w, "timber-debt", here, Weapon::TimberDebt, "A Debt in Timber", "etta",
		{{"the woodcutters' pay book", OnLand(262.f, 778.f), "guarded:debt-men"}, {"a wedge of heartwood", OnLand(330.f, 760.f), "cut"}, {"a whetstone from the crag", Vec3(147.f, 951.f, 102.36f) * kM, "climb"}},
		"The wedge is the handle, the stone is the edge, and the book heated the forge. The last page said PAID when it went in. I wrote that. By then it was true.");
	q.defs.back().change = "Twelve years of debt went up the chimney of the axe-smith's forge. The woodcutters wave at the smoke.";
	f.Hail("etta", "!active:timber-debt !done:timber-debt ending:none", "You have the shoulders for it. You have not got the axe for it.");
	f.Say("etta", "at:timber-debt=find", {"Book, wedge, stone. The book is with three men in the hills north of the road. They read it aloud to one another. It is not even a good book."});
	f.Say("etta", "done:timber-debt ending:take", {"I made that axe for somebody. It is on your back, so it must have been you. I do not keep books any more."});
	f.Say("etta", "night", {"I work at night. By day the woodcutters come and thank me, and I get nothing done."});
	f.Say("etta", "done:timber-debt", {"The woodcutters paid me anyway. In wood. I have twelve years of wood.", "An axe is a debt. You owe it a tree, or it goes sour on you."});

	Cache(q, w, "nest-thief", here, Weapon::NestThief, "Four Stones for Four Eggs",
		{{OnLand(228.f, 884.f), "Blue eggshell on the path, and beside it a round pebble. Swifts do not carry pebbles. More shell lies on the far side of the shrine, toward the tall roofs."},
			{OnLand(270.f, 892.f), "A sum, scratched low down where a child would reach: \"4 EGGS = 4 STONES.\" Below it, smaller: \"THEY ARE STILL SITTING ON THEM. SORRY.\""},
			{OnLand(284.f, 886.f), "Bare footprints in the old plaster, going up the corner of the pagoda. None come down. At the very top there is a nest, and something in it that is not a bird."}},
		Vec3(291.4f, 878.f, 84.6f) * kM, "still");
	q.defs.back().thanks = "A sling, a bag of seed pods and a list of sums. The last one is right.";
	q.defs.back().change = "The swifts are back on the pagoda. They have kept one of the stones.";

	f.Ask("hinds-leap", {"I drive the deer, so that the hunters have something to miss. I have had enough of it.",
		"So I made five hinds out of wood. They hang between the trees and jump, the way a hind does when a twig breaks. People may shoot at those.",
		"No guns. The real ones are standing behind you, and they have heard enough of guns. Hit all five, and I have a bow for you that shoots best out of a jump."});
	Marksman(q, w, "hinds-leap", here, Weapon::HindsLeap, "Five Wooden Hinds", "yuki", OnLand(299.f, 905.f),
		{{OnLand(312.f, 905.f, 1.5f), {0.f, 220.f, 0.f}, 5.2f, 0}, {OnLand(318.f, 914.f, 1.7f), {0.f, 260.f, 0.f}, 6.f, 0}, {OnLand(322.f, 899.f, 1.8f), {0.f, 0.f, 70.f}, 4.4f, 0}, {OnLand(327.f, 920.f, 2.2f), {0.f, 300.f, 0.f}, 6.6f, 0}, {OnLand(315.f, 893.f, 1.6f), {160.f, 0.f, 0.f}, 5.f, 0}},
		45.f, "silent");
	q.defs.back().thanks = "All five. They jumped so nicely. Take the bow, and go on aiming at wood.";
	q.defs.back().change = "The wooden hinds still hang by the pagoda. Yuki is carving a sixth. It has a cross face.";
	f.Say("yuki", "at:hinds-leap=hit", {"From the stone. If you miss, say sorry. It is only polite."});
	f.Say("yuki", "ending:take", {"Do you shoot? No? Then stand there and be a deer for a moment. You have the look."});
	f.Say("yuki", "rain", {"They swell in the rain. The third one is getting fat."});
	f.Say("yuki", "done:hinds-leap", {"A hind came last night and stood in front of the third one for an hour. I did not know where to look.", "I say sorry to the wood before I cut it. The bowyer says sorry afterwards. That is the difference between us."});

	std::vector<Vec3> ring = {OnLand(236.f, 905.f)};
	for (int i = 0; i < 5; ++i) { const Vec3 d = YawDir(72.f * static_cast<float>(i)) * 5.5f; ring.push_back(OnLand(236.f + d.x, 905.f + d.y)); }
	RegionTrial(q, w, "root-and-branch", here, Weapon::RootAndBranch, "Root and Branch", "cedar-monk", TrialKind::Puzzle, ring, "", 100.f);
	q.folk.Ask("root-and-branch", {"Five lamps, for the five cedars that were here before the shrine.", "They light in the order the trees fell. Whoever can say it after them may have the sickle that felled the last."});
}
} // namespace

void QuestsCedar(QuestLog& q, const World& w)
{
	WhatTheBellIsFor(q); ThirdReed(q); ValeArms(q, w);
	// The road south, for whoever has seen the Vale first.
	q.folk.Once("orla", "done:mill-rope !done:tide-lamps ending:none", "heard-road-harbor", "My flour used to go down to the Harbor. The carter says that the lamps are out there, and he will not drive toward a place he cannot see.");
}
} // namespace ab
