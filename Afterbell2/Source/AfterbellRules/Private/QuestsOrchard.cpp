#include "SourceKit.h"

// The Orchard of Names. Four Hundred Lines gives a village its names back, and one line of the register can only hold one of two women. The Last Fan is about a man who forgets,
// and What the Deer Eat about a boy who does not give up.
namespace ab
{
void QuestsOrchard(QuestLog& q, const World& w)
{
	using namespace kit;
	const Region land = Region::OrchardOfNames;
	const auto At = [&w](const char* id) { const Thing* t = w.FindThing(id); return t ? t->pos : Vec3(); };
	FolkBook& folk = q.folk;

	// --- Four Hundred Lines ---------------------------------------------------------------------------------------------
	const Vec3 book = At("register-keeper");
	{
		QuestDef d; d.id = "four-hundred-lines"; d.name = "Four Hundred Lines"; d.giver = "register-keeper"; d.kind = QuestKind::Deed; d.region = land; d.xp = 450;
		d.steps = {
			Read("read", "Read the village register, beside its keeper in the market", {"note-register"}),
			Use("tablets", "Take down five name tablets: four on the root bridges over the market, one on the roof of the school", {"tablet-loos", "tablet-ferrer", "tablet-kuiper", "tablet-oost", "tablet-dray"}),
			Clear("wax", "The wax men in the market have stopped standing still. Keep them off the register", "orchard-register"),
			Decide("graft", "Fetch the grafted tablet from the foot of the great tree and give it to the woman whose line it shall be", "last-line", "tablet-graft"),
			Wait("aloud", "Wait at the register for dusk. Brannoc reads all of it aloud, and somebody has to turn the lamp up", "dusk", book, 1100.f),
			Make("lynx", Goal::Befriend, "Something with tufted ears has come down from the great tree. Go to it on foot, and slowly")};
		d.steps.back().targets = {"veil"};
		d.mount = static_cast<int>(Mount::Veil); d.stands = OnLand(1345.f, 3607.f); d.faces = 200.f;
		d.thanks = "Four hundred lines, and four hundred of them are people. Come at dusk. I do the voices.";
		d.change = "The register is whole and is read aloud at dusk. The wax men are gone from the square, the grove is in leaf, and the well with the tree in it gives water again.";
		d.on = {LayerOf(land, 4)}; d.off = {LayerOf(land, 0)}; d.quiet = {"orchard-wax-men", "orchard-north-streets"};
		q.defs.push_back(d);
	}
	{
		ChoiceDef c; c.id = "last-line"; c.quest = "four-hundred-lines"; c.title = "One line, two women";
		c.question = "The tablet says Ilka Marren, and grown into it, in a smaller hand: Ruth. The register has one empty line. One was lost and wants to be found. One has lived as her for eleven years.";
		c.side[0] = {"found", "well-woman", "Give it to the woman at the well", "Ilka Marren is written in, and can be called home to the house she was born in. The other keeps her own old name, Ruth, and the well.",
			"That is me, then. It is heavier than I remember. Tell her she can leave the loom where it is.", {LayerOf(land, 5)}, {}, {}, {}, ""};
		c.side[1] = {"stayed", "row-weaver", "Give it to the woman at the loom", "The line stays with the one who nursed the mother and kept the house. The other takes a new name, and plants a tree for it.",
			"Eleven years I have waited for somebody to come and take it from me. You carried it here instead.", {LayerOf(land, 6)}, {}, {}, {}, ""};
		q.choices.push_back(c);
	}
	folk.Ask("four-hundred-lines", {"This is the village register. Four hundred lines. The last forty wiped themselves clean in the winter the wax men came.",
		"A name here hangs in a tree until it is wanted. Somebody took ours down and hid them where an old man does not climb.",
		"On the roots over the market, four of them. One on the school roof. Bring me five and I can write the rest from memory.",
		"Do not mind the wax men. They only stand there. In eleven years nobody has seen one sit."});

	folk.Say("register-keeper", "ending:any done:four-hundred-lines dusk", {"Line one. Aart Vos, rope. Line two. You will have to be patient, I do not skip."});
	folk.Say("register-keeper", "ending:keep done:four-hundred-lines", {"There is a blank line on the last page. I leave it for travelers who are sure how it is spelled. You looked at it for some time."});
	folk.Say("register-keeper", "ending:take done:four-hundred-lines", {"You looked for a name in my book yesterday, and you could not say whose. That happens. I keep a page for it."});
	folk.Say("register-keeper", "done:four-hundred-lines dusk", {"Line one. Aart Vos, rope. Line two. Sit down, it takes an hour, and the bees come late.", "Louder? They are only trees. But all right."});
	folk.Say("register-keeper", "done:four-hundred-lines night", {"Read, blotted, shut. I sharpen the pencils now. I do not use them. I like them sharp."});
	folk.Say("register-keeper", "done:four-hundred-lines rain", {"In rain I read under the shrine roof, and faster."});
	folk.Say("register-keeper", "done:four-hundred-lines chose:last-line=found", {"Line three hundred and eighty-eight, Marren, Ilka. She answered so loudly that the pigeons went up.", "Ruth has the well. She asked for no line yet. She said she would like to be asked twice."});
	folk.Say("register-keeper", "done:four-hundred-lines chose:last-line=stayed", {"Line three hundred and eighty-eight, Marren, Ilka. She said present so quietly that I read it again.", "Line four hundred and one is Linde. I had to rule it by hand. The book was printed for four hundred."});
	folk.Say("register-keeper", "at:four-hundred-lines=read", {"It is open. It is always open. The last pages are the clean ones."});
	folk.Say("register-keeper", "at:four-hundred-lines=tablets", {"Up the ramp of roots at the west end of the market, and then do not look down. I am told that helps.", "The fourth bridge was sawn through. The young ones jump it. You seem to be a young one.",
		"Dray hung on the school roof. He would have hated that. He was afraid of ladders."});
	folk.Say("register-keeper", "at:four-hundred-lines=wax", {"They are looking at the book. They have never looked at anything."});
	folk.Say("register-keeper", "at:four-hundred-lines=graft", {"One line left, and one tablet, and it has two names on it. I only write. I do not decide.", "The tablet hangs at the foot of the great tree. They are both here. They have been very polite to each other."});
	folk.Say("register-keeper", "at:four-hundred-lines=aloud", {"At dusk. Not before. The names carry better when it gets cool."});
	folk.Say("register-keeper", "at:four-hundred-lines=lynx", {"Eleven years since anything with ears came down from that tree. Do not run at it. I did."});
	folk.Say("register-keeper", "rain", {"Rain is the only thing that ever closed this book."});
	folk.Say("register-keeper", "night", {"I sleep beside it. Books walk."});
	folk.Say("register-keeper", "", {"Four hundred lines, and I can read three hundred and sixty of them.", "I sharpen forty pencils every morning. One for each of the lines I cannot fill."});
	folk.Hail("register-keeper", "dusk done:four-hundred-lines", "Shh. Line one.");
	folk.Hail("register-keeper", "!done:four-hundred-lines !active:four-hundred-lines", "You there, with the legs. Can you climb?");
	folk.Sound("done:four-hundred-lines dusk", book, "song", 11.f, 3200.f);
	folk.Lock("source-wood", "done:four-hundred-lines", "The well is dry. The tree in it is listening for something.");

	// The wax men stand about until the tablets are down. Nobody ever sees them go.
	for (const char* id : {"wax-1", "wax-2", "wax-3", "wax-4"})
	{
		folk.Only(id, "!past:four-hundred-lines=tablets");
		folk.Say(id, "past:four-hundred-lines=read active:four-hundred-lines", {"Its head has turned since this morning. Toward the roots.", "There is a thumbprint in its cheek. It is a child's."});
		folk.Say(id, "", {"It is warm to the touch. It has your collar, nearly.", "It stands as people stand who have forgotten what they came for.", "Somebody has hung a shopping basket on its arm. The turnips in it are old."});
	}

	// Two women. Until the last step one of them is not there yet, and the other is simply Ilka.
	folk.Only("well-woman", "past:four-hundred-lines=wax");
	folk.Stand("row-weaver", "at:four-hundred-lines=graft", OnLand(1316.4f, 3581.8f), 330.f);
	// Ruth's bucket goes down into the well, or finches have found the new tree.
	folk.Sound("chose:last-line=found", OnLand(1300.6f, 3596.2f), "splash", 17.f, 2800.f); folk.Sound("chose:last-line=stayed", OnLand(1352.f, 3594.6f), "birds", 12.f, 2800.f);
	folk.Stand("row-weaver", "chose:last-line=found", OnLand(1300.6f, 3596.2f), 60.f, OnLand(1299.f, 3603.f));
	folk.Stand("well-woman", "chose:last-line=found", OnLand(1306.6f, 3637.4f), 20.f);
	folk.Stand("well-woman", "chose:last-line=stayed", OnLand(1351.f, 3592.4f), 60.f);
	folk.Call("row-weaver", "chose:last-line=found", "Ruth, at the well");
	folk.Call("well-woman", "chose:last-line=found", "Ilka Marren");
	folk.Call("well-woman", "chose:last-line=stayed", "Linde, new to the book");
	folk.Say("well-woman", "at:four-hundred-lines=graft", {"I was going for turnips. That is the last thing I have. Eleven years, they tell me, and I still had the basket.",
		"She keeps it well, the house. I looked in at the window. She has moved nothing. I would have moved the clock.", "If nobody writes me down, nobody looks for me. I have tried it. It is very quiet."});
	folk.Say("well-woman", "chose:last-line=found night", {"I leave the lamp in the window. Not for anybody. I like to see that it is mine."});
	folk.Say("well-woman", "chose:last-line=found", {"The loom is still warm from her. I am bad at it. She comes on Thursdays and undoes what I did.", "My mother asked for me at the end, and somebody said: here. I have decided to be glad of it."});
	folk.Say("well-woman", "chose:last-line=stayed night", {"I sit with it at night. A tree does not know yet that it is called Linde either."});
	folk.Say("well-woman", "chose:last-line=stayed", {"Linde. After the tree I slept under. It fits better every day, like shoes.", "I went to the house once and knocked. She made tea. We talked about the clock."});
	folk.Say("row-weaver", "at:four-hundred-lines=graft", {"I came in out of the snow, and an old blind woman said: Ilka, shut the door. So I shut the door.",
		"Four years I nursed her. She died holding a hand and a name, and only one of them was right.", "If I am not Ilka, then nobody has been in that house for eleven years. The bread disagrees."});
	folk.Say("row-weaver", "chose:last-line=found rain", {"It rains into the well and nobody has to carry it. I could get used to this."});
	folk.Say("row-weaver", "chose:last-line=found", {"Ruth. I turned round when somebody said it, after eleven years. I was so surprised that I dropped the bucket.", "On Thursdays I go up and help her with the loom. She pulls everything too tight. It runs in the family, I almost said."});
	folk.Say("row-weaver", "chose:last-line=stayed night", {"I have said it aloud a few times, with the door shut. It still answers."});
	folk.Say("row-weaver", "chose:last-line=stayed", {"My line, my house, and a woman by the great tree who waves to me. I have asked her for Sunday.", "I told the mother's picture all of it. She took it as she took everything. She was a picture."});
	folk.Say("row-weaver", "active:four-hundred-lines", {"Is it true you are taking down names? Mine is up there somewhere. Leave it, if it is any trouble."});
	folk.Say("row-weaver", "night", {"I count threads at night. It is cheaper than sleeping."});
	folk.Say("row-weaver", "", {"Third house on the avenue. It was my mother's.", "I weave gray. People here ask for gray. The dye for the rest grows on trees, and nobody wants to upset the trees."});

	folk.Only("bas-kuiper", "past:four-hundred-lines=aloud");
	folk.Say("bas-kuiper", "ending:any done:four-hundred-lines night", {"They say the ferry has stopped asking. I would have told it six. I always say six first."});
	folk.Say("bas-kuiper", "chose:last-line=found done:four-hundred-lines", {"Ilka brought me turnips. She said she owed somebody turnips. They were very bad turnips."});
	folk.Say("bas-kuiper", "chose:last-line=stayed done:four-hundred-lines", {"Linde is teaching me to plant. She talks to it. I said, it cannot hear you. She said, neither could I."});
	folk.Say("bas-kuiper", "", {"I was six on the tablet and I am seventeen now, and nobody has a chair my size.", "I had my hand on its cheek when it happened. I wanted to know if it was warm. It is."});
	folk.Say("orchard-cat", "done:four-hundred-lines dusk", {"It sits on the open page. Brannoc reads round it."});
	folk.Say("orchard-cat", "ending:keep", {"It looks at you as if you had at last got something right."});
	folk.Say("orchard-cat", "", {"It has a name. It is not telling.", "It lies on the register, on the lines from L to N. They are always a little warm."});

	// --- The Last Fan ---------------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "last-fan"; d.name = "The Last Fan"; d.giver = "fan-maker"; d.region = land;
		d.steps = {
			Use("leaves", "Find the leaves Fedor's wife hid for him: at the school door, behind the sap press, in the ring of five trees, on Roll-Call Hill", {"leaf-bud", "leaf-green", "leaf-red", "leaf-bare"}),
			Order("ribs", "Set the four leaves on the ribs of the fan in the order of her year. Fedor may still know where it began", {"rib-red", "rib-bare", "rib-bud", "rib-green"}, "The fan will not close. Her year did not begin like that. Ask Fedor when she was born."),
			Wait("wind", "Wait with Fedor until there is wind. He will not open a fan in still air", "wind", At("fan-maker"), 1000.f),
			Talk("open", "Let Fedor open the fan", "fan-maker")};
		d.thanks = "I know you. You are the one with the leaves. Do not tell me your name, I want to see if I still have it tomorrow.";
		d.change = "Fedor's shop has its banners out again, and he knows you when you come by. Most days.";
		d.on = {LayerOf(land, 7)}; d.gift = Weapon::MemoryLeaf;
		q.defs.push_back(d);
	}
	folk.Ask("last-fan", {"Good day. Have we met? I make fans. I count the folds aloud, and at nine I lose my place, so all my fans have nine.",
		"My wife knew that I would begin to forget. So she hid four leaves, where the four best days had been, and told me where. You see the difficulty.",
		"I wrote it on my cuff, and then somebody washed the shirt. School. Press. Five trees. The hill. That is all that would not come out.",
		"I have one good fan left to make. I would like to make it while I still know who it is for."});
	folk.Say("fan-maker", "at:last-fan=leaves", {"School, press, five trees, hill. We met at the school. I was carrying a ladder. I do not remember why, but I remember the ladder.", "Good day. Have we met? Ah. You are the one with my leaves. Go on, go on."});
	folk.Say("fan-maker", "at:last-fan=ribs", {"She was born in October. She said a year that begins in the snow has something to hide.", "Red first. No. Yes. She always laid the red one first and laughed at me."});
	folk.Say("fan-maker", "at:last-fan=wind", {"Not in still air. In still air it is only a stick with opinions."});
	folk.Say("fan-maker", "at:last-fan=open", {"There. That is her, laughing, at the ladder. Take it. I have seen it now, and I would only put it somewhere safe."});
	folk.Say("fan-maker", "done:last-fan ending:any", {"You have been away and come back. I know, because I asked everybody who came by whether they were you."});
	folk.Say("fan-maker", "done:last-fan chose:last-line=stayed", {"Ilka from the third house brings me soup. I called her by her name, and she wept into it. It was better for the salt."});
	folk.Say("fan-maker", "done:last-fan chose:last-line=found", {"There are two of them now, Ilka and Ruth. I mix them up. They say that everybody does."});
	folk.Say("fan-maker", "done:last-fan rain", {"The leaves in the banners curl when it rains. She curled too. Terrible hair."});
	folk.Say("fan-maker", "done:last-fan", {"I know you. You are the one with the leaves.", "Ten! I got to ten folds this morning. I had to sit down."});
	folk.Say("fan-maker", "night", {"Good evening. Have we met? It is hard to tell in this light. It was hard at noon."});
	folk.Say("fan-maker", "", {"Good day. Have we met?", "Seven, eight, nine. Good day. Have we met?"});

	// --- What the Deer Eat ----------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "what-deer-eat"; d.name = "What the Deer Eat"; d.giver = "sapling-boy"; d.region = land; d.xp = 220;
		d.steps = {
			Herd("drive", "Whistle for your mount and drive three deer out of the saplings, along the terrace and into the pen at its north end", 3, {OnLand(1436.f, 3222.f), OnLand(1462.f, 3206.f), OnLand(1490.f, 3180.f)}, 900.f, 1, "They have turned back to the saplings. Stay behind them and go slowly."),
			Use("strings", "Tie Joost's three bells to the strings round the saplings", {"string-bell-1", "string-bell-2", "string-bell-3"}),
			Talk("told", "Tell Joost it is done", "sapling-boy")};
		d.thanks = "Fourteen planted, fourteen standing. I have had to start a new stone.";
		d.change = "The deer are in the pen on the terrace, and the bells round the saplings ring when the wind goes through them.";
		d.heals = 1;
		q.defs.push_back(d);
	}
	folk.Ask("what-deer-eat", {"I mind the saplings. When somebody is born they plant one here and hang the name on it. The deer eat the string, and then the wind has the name.",
		"There are three people in the village called Hey You because of those deer. My uncle is one.",
		"They will not go for me. They would go for somebody on a horse. There is a pen at the end of the terrace, and the gate looks this way."});
	folk.Say("sapling-boy", "at:what-deer-eat=drive", {"Get behind them first. Then slowly. My uncle shouted, and they ate his hat.", "If they look at you, stop. If they look at the pen, go."});
	folk.Say("sapling-boy", "at:what-deer-eat=strings", {"The bells are from my grandmother's sleigh. She does not know yet."});
	folk.Say("sapling-boy", "at:what-deer-eat=told", {"I heard them from here! All three. Here, from my grandmother. It is for people who fall out of trees. We get a lot of that."});
	folk.Say("sapling-boy", "done:what-deer-eat night", {"I am allowed out until the bells stop. There is wind tonight. I checked."});
	folk.Say("sapling-boy", "done:what-deer-eat done:four-hundred-lines", {"Brannoc read all fourteen at dusk. The babies slept through it. I did not."});
	folk.Say("sapling-boy", "done:what-deer-eat", {"Fourteen planted, fourteen standing. I have had to start a new stone.", "I brush the deer on Sundays. They still eat hats."});
	folk.Say("sapling-boy", "night", {"I sit up with them. Somebody has to. I am eleven, that is nearly twelve."});
	folk.Say("sapling-boy", "", {"Do not step on that one. That is my cousin.", "I count them every hour. It is always fewer."});
	folk.Hail("sapling-boy", "!done:what-deer-eat !active:what-deer-eat", "Hey! Do you have a horse?");
	for (const char* id : {"pen-deer-1", "pen-deer-2", "pen-deer-3"}) { folk.Only(id, "past:what-deer-eat=drive"); folk.Say(id, "", {"It looks past you and goes on chewing.", "There is a bit of string at the corner of its mouth. You can read half a letter on it."}); }
	folk.Sound("done:what-deer-eat wind", At("string-bell-2"), "harness", 5.f, 3800.f);

	// --- What everybody says --------------------------------------------------------------------------------------------
	folk.Say("@orchard", "night done:four-hundred-lines", {"I heard my name at dusk. I was in the bath. I said present anyway.", "The square is so wide without them. I still walk round where they stood."});
	folk.Say("@orchard", "dusk done:four-hundred-lines", {"Quiet now. He is at the letter D.", "He has reached my street. Excuse me."});
	folk.Say("@orchard", "ending:keep done:four-hundred-lines", {"Four hundred and one, and a blank. He says the blank is taken."});
	folk.Say("@orchard", "ending:take done:four-hundred-lines", {"You asked me yesterday if I knew a name that you had lost. I have asked my trees. They were kind about it."});
	folk.Say("@orchard", "chose:last-line=found done:four-hundred-lines", {"Ilka came home with the same basket. The shop put the turnips on her mother's bill.", "Ruth draws a full bucket and never spills. That is how you know she was not born here."});
	folk.Say("@orchard", "chose:last-line=stayed done:four-hundred-lines", {"The one who was lost has planted a tree and called herself after it. I have known people with worse reasons.", "Ilka from the third house has bought red thread. Red! After eleven years."});
	folk.Say("@orchard", "active:four-hundred-lines past:four-hundred-lines=tablets", {"Four hundred lines! My grandmother is on the second page. She was a trial to everybody."});
	folk.Say("@orchard", "active:four-hundred-lines", {"Is that you up there on the roots? Mind the lichen.", "If you find one that says Hey You, that is a joke of my father's."});
	folk.Say("@orchard", "rain !done:four-hundred-lines", {"When it rains they shine a little. The wax ones. I wish they would not."});
	folk.Say("@orchard", "freed:root-chapel !done:four-hundred-lines", {"Aurel has the chapel again. He says there is a line for everybody in heaven. We would settle for one down here."});
	folk.Say("@orchard", "freed:briar-manor !done:four-hundred-lines", {"Vesna made up nineteen beds at the manor. I slept in one. I did not dream of anybody's name."});
	folk.Say("@orchard", "!done:four-hundred-lines", {"Good day to you. I would tell you my name, but I should have to look it up.", "I greet the wax ones as well. It costs nothing, and one never knows.", "The harvest is early, or we are late. Nobody has written down which.", "We call the dog Dog. It saves trouble."});

	// --- Weapons of the Orchard -------------------------------------------------------------------------------------------
	Bounty(q, w, "hooked-moon", land, Weapon::PrunersMoon, "The Hooked Moon",
		"Wanted: the Night Pruner. Takes only branches with a tablet on them. Last heard at the five trees on the hill over the western road.",
		OnLand(1318.6f, 3607.4f), {{OnLand(1217.f, 3184.6f), "Somebody was disturbed here. A branch is cut half through, from below, right over a tablet. The drips of sap go downhill, to the yard beside the avenue."},
			{OnLand(1300.f, 3147.f), "A ladder of nine rungs. The tenth has gone along as firewood. Dog prints, and a dragged branch, up toward Roll-Call Hill."},
			{OnLand(1471.f, 3114.f), "Smoke, north along the terrace. Somebody burns fruit wood and hums. The dogs have stopped here to eat a shoe."}},
		"orchard-pruner", "He lowers the hook. The topmost tablet on his belt is his own, and he has not noticed.");
	Commission(q, w, "honeycomb", land, Weapon::Honeycomb, "Something Sticky", "freed-root-chapel-smith",
		{{"a comb of old wax", Vec3(1141.6f, 3547.2f, 68.33f) * kM, "climb"}, {"resin from a name tree", OnLand(1457.f, 3474.f), "cut"}, {"the chapel hinge", OnLand(1577.f, 3401.f), "guarded:orchard-hinges"}},
		"Wax for the head, resin for the grip, and a hinge that knows how to hold on. Do not put it down on a tablecloth.");
	folk.Ask("honeycomb", {"I make hinges. A mace is only a hinge that has lost its door. I could make you one that holds on to people.",
		"I want a comb of old wax. Ferrer's bees moved on to the flat roof of the school when he was forgotten. And resin from a name tree, on the slope west of here.",
		"And my own hinge, from the chapel door. The people who took it collect doors. They sit up by the Roof Garden with nowhere to put them."});
	Cache(q, w, "seed-vault", land, Weapon::SeedVault, "The Clean Seed",
		{{OnLand(1730.f, 2701.f), "Scratched into the boat, under the sapling: WE KEPT ONE BAG CLEAN OF WAX. A row of small arrows runs along the shore road to the east."},
			{OnLand(1700.f, 2799.f), "The arrows again, on a milestone. Here they turn uphill, on to the terraces in the south-east. Under them: UNDER THE BRANCH THAT ONLY THE WIND LIFTS."}},
		OnLand(1622.f, 2957.f), "wind");
	Marksman(q, w, "mourner", land, Weapon::Mourner, "Seven Quiet Bells", "hired-mourner", OnLand(1556.f, 2923.f),
		{{OnLand(1569.f, 2914.f, 2.6f), {}, 0.f, 0}, {OnLand(1572.f, 2919.f, 3.2f), {}, 0.f, 0}, {OnLand(1573.f, 2924.f, 2.4f), {}, 0.f, 0}, {OnLand(1571.f, 2929.f, 3.4f), {}, 0.f, 0},
			{OnLand(1567.f, 2934.f, 2.6f), {}, 0.f, 0}, {OnLand(1575.f, 2916.f, 4.2f), Vec3(0.f, 160.f, 0.f), 6.f, 0}, {OnLand(1575.f, 2930.f, 4.4f), Vec3(0.f, 160.f, 0.f), 7.f, 0}}, 60.f, "silent");
	folk.Ask("mourner", {"I weep for money. It is honest work. By the hour, or by the relative.",
		"Seven people up here have nobody, so I hung each of them a coin with a hole in it. Whoever touches one has visited. My arm is not what it was.",
		"Visit all seven for me, from the stone. Quietly, please. They have had enough bells."});
	folk.Say("hired-mourner", "done:mourner", {"Seven visits in one minute. I sat down and wept, and nobody had paid me. It was quite refreshing.", "I practice the sigh in the mornings. This one is for uncles."});
	folk.Say("hired-mourner", "rain", {"Rain is bad for trade. Everybody looks as if they had hired somebody."});
	folk.Say("hired-mourner", "", {"I weep for money. It is honest work.", "I practice the sigh in the mornings. This one is for uncles."});
	RegionTrial(q, w, "last-basket", land, Weapon::BloodPlum, "The Last Basket", "plum-foreman", TrialKind::Fight, {OnLand(1672.f, 3142.f)}, "orchard-basket", 150.f);
	folk.Ask("last-basket", {"One basket. That is what is left of a harvest. They come for it three times every evening, and each time there are more of them.",
		"My pickers used to stand on that stone and hold it. It was a custom. There was a prize, a sword the color of the fruit. Nobody has asked for it lately."});
	folk.Say("plum-foreman", "done:last-basket", {"Forty-one plums. I have counted them twice. You may have one. Forty.", "I still count baskets in my sleep. Last night I got to two."});
	folk.Say("plum-foreman", "", {"One basket. That is what is left of a harvest.", "I count baskets in my sleep. It does not take long."});
}
} // namespace ab
