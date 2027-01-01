#include "SourceKit.h"

// The Mirror Coast. Two Crews puts the light back on the heights, with oil for one side of it. The Key Without a Door is about a light that was put out on purpose,
// and A Close Shave about a barber who cannot see what he is doing.
namespace ab
{
void QuestsMirror(QuestLog& q, const World& w)
{
	using namespace kit;
	const Region land = Region::MirrorCoast;
	const auto At = [&w](const char* id) { const Thing* t = w.FindThing(id); return t ? t->pos : Vec3(); };
	FolkBook& folk = q.folk;

	// --- Two Crews ------------------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "two-crews"; d.name = "Two Crews"; d.giver = "tower-keeper"; d.kind = QuestKind::Deed; d.region = land; d.xp = 450;
		d.steps = {
			Wait("tide", "Go to Tobin at the top of the keepers' way, above the cove, and wait with him for low water", "low-tide", At("mate-tobin"), 900.f),
			Deliver("stones", "Tobin counts the water. Run the keepers' way along the cliff and over the stones to Jorunn's crew at the fallen light", "mate-tobin", "skipper-jorunn", 120.f, "The stones are under water again. Tobin is ready to count from the beginning."),
			Carry("lens", "Carry the lens up the tower in three parts: from Bertil's boat, from a boat by the road, from the gallery below the cliff edge", {"lens-foot", "lens-cap", "lens-belt"}, "lens-frame", true, "It has broken into splinters. Astrid takes a deep breath and grinds another. Set your feet."),
			Clear("wreckers", "Somebody would like the coast to stay dark. Keep the wreckers off the tower", "mirror-tower"),
			Wait("dark", "Wait for night with the two crews, round their one fire below the tower", "night", OnLand(1590.f, 4706.f), 1500.f),
			Decide("oil", "Carry the last jar of oil up the tower and fill one of the two lamps", "one-lamp", "last-oil")};
		d.thanks = "Twenty years I kept it from the inside. I had no idea it was so slow, and so sure of itself.";
		d.change = "The light on the heights turns every night and is seen from three regions. Two crews keep the road to the Silver Docks, and nobody lies in wait below Gannet Head.";
		d.on = {LayerOf(land, 4)}; d.off = {LayerOf(land, 0)}; d.quiet = {"mirror-wreckers", "mirror-heights", "mirror-far-road"};
		q.defs.push_back(d);
	}
	{
		ChoiceDef c; c.id = "one-lamp"; c.quest = "two-crews"; c.title = "Oil for one side";
		c.question = "One jar fills one lamp for one night. On the harbor side, two crews could row home before morning. On the sea side, a third boat is still out, with four people and no light to steer by.";
		c.side[0] = {"harbor", "lamp-harbor", "Fill the harbor lamp", "Two crews row home tonight, nine days late. The small Anna has to find the coast by the stars, and it will take her longer.",
			"The harbor side takes the flame. Down in the cove somebody starts to sing, and somebody else starts to row.", {LayerOf(land, 5)}, {}, {}, {}, ""};
		c.side[1] = {"sea", "lamp-sea", "Fill the sea lamp", "The small Anna can steer for it and be in by morning. The two crews stay on the grass with their one fire until there is more oil.",
			"The sea side takes the flame. Far out, very small, a lantern goes up and down, twice.", {LayerOf(land, 6)}, {}, {}, {}, ""};
		q.choices.push_back(c);
	}
	folk.Ask("two-crews", {"I am the keeper. That is the tower. What is missing is the light. It has been missing for nine years, and two boats have come to grief on it this month.",
		"Two crews, one village, and they do not speak. Each says the other should have carried the lantern. Bertil has my fire, Jorunn sits in the cove at the fallen light.",
		"The wreckers took my lens apart, but nobody buys a third of a lens. The parts are still about. I can put it together. I cannot carry it.",
		"Fetch Jorunn's crew first. The stones to her are under water most of the day. Her mate Tobin counts it, at the top of the keepers' way."});

	const Vec3 lamp = At("lens-frame") + Vec3(0.f, 0.f, 26.f), fire = OnLand(1590.f, 4706.f);
	// It has two rays and turns once in forty seconds, so one of them comes by every twenty. By day it stands still. Whoever is within a kilometre and a half can see it: that is the edge of the Orchard, and the gate to the lake.
	folk.Turn("night done:two-crews", Piece::LensHead, lamp, 104.f, 9.f, false, {1.f, 1.f, 1.f}, "past:two-crews=lens");
	folk.Turn("night done:two-crews", Piece::LightSweep, lamp + Vec3(0.f, 0.f, 84.f), 104.f, 9.f, false, {1.f, 1.f, 1.f}, "night done:two-crews");
	folk.Sound("night done:two-crews", lamp, "winch", 10.f, 2600.f);
	folk.Sound("at:two-crews=dark", fire, "song", 14.f, 3000.f);
	// The harbor bell answers the light, or the small Anna knocks against the stones below the tower.
	folk.Sound("chose:one-lamp=harbor", OnLand(1350.f, 5438.f), "bell", 37.f, 7000.f); folk.Sound("chose:one-lamp=sea", OnLand(1591.f, 4713.2f), "clatter", 15.f, 3400.f);
	folk.Lock("source-light", "done:two-crews", "A wick burns up there. Without its lens it shines for the gulls.");

	folk.Say("tower-keeper", "at:two-crews=tide", {"Tobin is at the top of the keepers' way, above the cove. He counts out loud. You will hear him before you see him."});
	folk.Say("tower-keeper", "at:two-crews=stones", {"Still dry? Then you have not been. A hundred breaths, and do not stop to look at the view."});
	folk.Say("tower-keeper", "at:two-crews=lens", {"Up the stair, slowly, with both hands. I can grind another. I would rather not.", "The wreckers have a gallery under the cliff edge, north of here. They hid the belt of it there. It is a good gallery. They should have been carpenters.",
		"If you fall with it, it breaks. If you put it down, it does not. I should not have to say this, and yet."});
	folk.Say("tower-keeper", "at:two-crews=wreckers", {"Well, they have noticed."});
	folk.Say("tower-keeper", "at:two-crews=dark", {"Now we wait. I am good at it. I have a watch without hands, for this sort of thing."});
	folk.Say("tower-keeper", "at:two-crews=oil", {"One jar. I had nine years to buy oil, and I bought a watch.", "I have kept lamps for twenty years. I have never had to choose who they are for. You are up there. You choose."});
	folk.Say("tower-keeper", "done:two-crews ending:keep", {"There is somebody on your mind when you look at it. Look as long as you like. It comes round."});
	folk.Say("tower-keeper", "done:two-crews ending:take", {"You stood here last night and asked me who it was for. I said: everybody. You did not seem to think that was all of it."});
	folk.Say("tower-keeper", "done:two-crews night", {"There. And there. And there. I have wound my watch by it.", "The old light stood with its feet in the sea, and things climbed up to it. Mine stands on grass. I have thought about that a good deal."});
	folk.Say("tower-keeper", "done:two-crews chose:one-lamp=harbor", {"They rowed home by it, both of them, side by side. I heard them arguing all the way to the bar.", "The small Anna came in two days later at Gannet Head, seven miles wrong. All four of them. I have bought oil."});
	folk.Say("tower-keeper", "done:two-crews chose:one-lamp=sea", {"The small Anna came straight up the light like a cat up a stair. They had burned the oars to keep warm.", "The two crews sat on my grass for six more nights. They have started to finish each other's sentences. It is worse than before."});
	folk.Say("tower-keeper", "rain", {"In rain I wind the watch twice."});
	folk.Say("tower-keeper", "night", {"This is when it should be lit. I still get up for it."});
	folk.Say("tower-keeper", "", {"I kept it for twenty years, and I have never seen it from below.", "It has no hands, no. I only like the winding."});
	folk.Hail("tower-keeper", "!done:two-crews !active:two-crews", "You have both arms. Good. Come here.");
	folk.Stand("tower-keeper", "done:two-crews night", OnLand(1592.4f, 4722.f), 10.f);

	folk.Say("mate-tobin", "at:two-crews=tide", {"Not yet. Listen. When it stops sucking at the stones, then.", "Sit down. It goes quicker if nobody watches."});
	folk.Say("mate-tobin", "at:two-crews=stones", {"Low water. Now! One. Two. Three. Tell Jorunn that Astrid is mending it!", "Again? Then again. Now! One. Two."});
	folk.Say("mate-tobin", "past:two-crews=stones", {"She came up the keepers' way in her stockings, with her boots round her neck. I had counted to ninety-one.", "I still count. I got to four thousand yesterday. Nobody interrupted."});
	folk.Say("mate-tobin", "", {"I count the water. It is not a gift. It is only boredom.", "Jorunn is over there at the fallen light. The stones are dry for a minute and a half, twice a day. We shout."});
	folk.Say("skipper-jorunn", "at:two-crews=stones", {"Astrid is mending it? Then I will come up. Not for Bertil. Take my place by the wall, it is almost dry."});
	folk.Say("skipper-jorunn", "past:two-crews=stones !done:two-crews night", {"Bertil's crew sings flat. We have sung the same song at each other since eight. It is nearly in time."});
	folk.Say("skipper-jorunn", "past:two-crews=stones !done:two-crews", {"That side of the fire is theirs. This side is ours. The boy goes back and forth. He says there is only one fire.", "My youngest has slept at the neighbors' for nine nights. She will be calling them Mother."});
	folk.Say("skipper-jorunn", "done:two-crews ending:any night", {"No bell, no boat at four in the morning. The youngest sleeps through. I do not. I lie there and listen to nobody counting."});
	folk.Say("skipper-jorunn", "chose:one-lamp=harbor done:two-crews", {"Home at two in the morning. She woke up, looked at me and asked whether I had brought anything.", "We share this road now, he and I. We are both called Anna, in a way."});
	folk.Say("skipper-jorunn", "chose:one-lamp=sea done:two-crews", {"She took her first steps while I sat on that grass. I have had it described to me by four people. They do not agree.", "I would have filled the same lamp. I have said so to everybody, some of them twice."});
	folk.Say("skipper-jorunn", "rain", {"The wet side of the cove. Bertil has the fire, of course he has."});
	folk.Say("skipper-jorunn", "", {"The Anna. No, the other Anna. There was one stencil in the village.", "If Bertil had carried the lantern, we would both be at home. Tell him that. No, do not."});
	folk.Say("skipper-bertil", "past:two-crews=stones !done:two-crews", {"She has come up here to be angry with me at close range. It is warmer than before, I will say that.", "My brother is on the small Anna. The other two of us ran aground looking for him. So."});
	folk.Say("skipper-bertil", "done:two-crews ending:any night", {"They say the ferry stopped asking. We never paid it. We went round. Thirty years, and nobody noticed."});
	folk.Say("skipper-bertil", "chose:one-lamp=harbor done:two-crews", {"My brother came in at Gannet Head with a broken arm and a very good story. I believe the arm.", "We keep this road now, her crew and mine. She takes the even nights. She says they are colder."});
	folk.Say("skipper-bertil", "chose:one-lamp=sea done:two-crews", {"My brother walked up the beach and asked what was for supper. I hit him, and then I cooked.", "We keep this road now, her crew and mine. After six more nights round one fire nobody could think of a reason not to."});
	folk.Say("skipper-bertil", "night", {"We sing so that the small Anna hears us, if she is near. It also annoys Jorunn, if the wind is right."});
	folk.Say("skipper-bertil", "", {"Nine days on this grass, and that woman's crew has the dry side of the cove.", "Mine is the Anna. There are others. They copied."});
	folk.Say("ships-boy", "at:two-crews=lens", {"The foot of it is in our boat. Bertil was cooking soup in it. I washed it. Mostly."});
	folk.Say("ships-boy", "chose:one-lamp=harbor done:two-crews", {"I steered! Straight down the light, both boats behind me. They shouted at me from two sides, so I went down the middle."});
	folk.Say("ships-boy", "chose:one-lamp=sea done:two-crews", {"I saw them first. I said, there is a star, and it is swearing. That was the cook."});
	folk.Say("ships-boy", "", {"I am twelve. I steered once. It was not that time, whatever they say.", "They both tell me to tell the other one things. I leave out the words."});
	folk.Say("tower-gull", "", {"It looks at your pockets, one after the other.", "It has one leg and stands on it. It could sit. It does not want to talk about it."});
	folk.Only("small-cook", "chose:one-lamp=harbor"); folk.Only("small-cook", "chose:one-lamp=sea");
	folk.Say("small-cook", "chose:one-lamp=harbor", {"By the stars, and it was cloudy. We came in at Gannet Head. I made soup from a belt. Nobody has said thank you for the belt.", "They tell me the light was on. For the harbor. Well. Somebody should get home on time."});
	folk.Say("small-cook", "chose:one-lamp=sea", {"Twelve nights we had looked for that light, and then it was simply there, like a lamp in a kitchen.", "There were three Annas. We are the small one. We are the one that came in by itself."});
	folk.Stand("small-cook", "chose:one-lamp=harbor", OnLand(1337.f, 5446.f), 200.f);

	// Jorunn comes up when the stones are dry, and afterwards both of them keep the road to the docks.
	folk.Stand("skipper-jorunn", "done:two-crews", OnLand(1312.6f, 5259.f), 0.f); folk.Stand("skipper-jorunn", "past:two-crews=stones", OnLand(1592.8f, 4713.4f), 220.f);
	folk.Stand("skipper-bertil", "done:two-crews", OnLand(1311.6f, 5254.f), 20.f, OnLand(1322.8f, 5290.f));
	folk.Stand("mate-tobin", "done:two-crews", OnLand(1330.f, 5350.f), 200.f);

	// --- The Key Without a Door -------------------------------------------------------------------------------------------
	const Vec3 seat = At("sail-mender");
	{
		QuestDef d; d.id = "key-without-door"; d.name = "The Key Without a Door"; d.giver = "sail-mender"; d.region = land;
		d.steps = {
			Read("entry", "Read what Sidonie's father wrote last, at the foot of the Dark Light", {"note-dark-light"}),
			Wait("low-sun", "Wait on the plateau until dusk, when the sun is low enough for the mirrors", "dusk", seat, 5200.f),
			Order("mirrors", "Turn the three mirrors so that the last sun runs from one to the next. Sidonie knows how he did it", {"crank-door", "crank-middle", "crank-west"}, "The spot of light runs off over the grass and is gone. He never began there. Ask Sidonie."),
			Use("wall", "The light stands on one stone in the wall of the Dark Light. See what is behind it", {"light-key"}),
			Talk("told", "Bring it to Sidonie", "sail-mender")};
		d.thanks = "Thirty-one names, and he stopped at thirty-one. I say them while I sew. It gives an even stitch.";
		d.change = "A lamp stands at the door of the Dark Light, where nothing can climb to it, and Sidonie has turned her chair round.";
		d.on = {LayerOf(land, 7)}; d.gift = Weapon::LighthouseKey;
		q.defs.push_back(d);
	}
	folk.Ask("key-without-door", {"I mend sails. I sit with my back to that thing, because my father kept it, and one winter he put it out and never said why. People said drink.",
		"He wrote one last line and hung it at the foot of the light. I have not read it. I was told it is short.",
		"And he had three mirrors out there that he turned every evening, after the lamp was out. A man with nothing to light. Go and see what they look at."});
	folk.Say("sail-mender", "at:key-without-door=entry", {"It hangs on the landward side. Read it there, please. Do not bring it here."});
	folk.Say("sail-mender", "at:key-without-door=low-sun", {"Whatever comes to a light. He wrote that? He never said whatever. He said weather.", "At dusk. He went out at dusk, with his hat on, as if to church."});
	folk.Say("sail-mender", "at:key-without-door=mirrors", {"From the far end. He always began at the light and walked back toward the sun, so that everything was ready before it came.", "The one by the light first, then the middle one, and the west one last. I watched him from the window. With my back to it, in the glass."});
	folk.Say("sail-mender", "at:key-without-door=wall", {"Behind a stone? He told my mother there was damp in that wall."});
	folk.Say("sail-mender", "at:key-without-door=told", {"A key for a door two men high, and no such door. Those are names of ships on it, thirty-one of them. So it was not the drink. Take it. Let me say them first."});
	folk.Say("sail-mender", "done:key-without-door done:two-crews night", {"Astrid's light goes over the sail while I sew, every twenty seconds. I put one stitch in for each."});
	folk.Say("sail-mender", "done:key-without-door beaten:reef_knight", {"I hear that what came to the light will not come any more. I told him. I said it to the wall, with the damp in it."});
	folk.Say("sail-mender", "done:key-without-door rain", {"I sew in the rain now. One gets to see how it comes in."});
	folk.Say("sail-mender", "done:key-without-door", {"Thirty-one names, and he stopped at thirty-one. I say them while I sew. It gives an even stitch.", "It is quite big, from the front."});
	folk.Say("sail-mender", "night", {"I sew by feel. It is not lit, you will have noticed."});
	folk.Say("sail-mender", "", {"I sit with my back to it. It has never complained.", "Sails, sheets, once a wedding dress. She sailed very well in it."});
	folk.Stand("sail-mender", "done:key-without-door", seat, 20.f);
	folk.Hail("sail-mender", "!done:key-without-door !active:key-without-door", "You are looking at it over my shoulder. Everybody does.");
	folk.Sound("done:key-without-door wind", OnLand(1632.f, 5140.f), "harness", 6.f, 3200.f);

	// --- A Close Shave ----------------------------------------------------------------------------------------------------
	{
		QuestDef d; d.id = "close-shave"; d.name = "A Close Shave"; d.giver = "barber"; d.region = land; d.xp = 220;
		d.steps = {
			Hunt("trail", "Follow what Barnabas's reflection has left behind it, from the edge of Saltglass down into the wood", {"shave-1", "shave-2", "shave-3"}, "mirror-barber", "It has gone back among the trees. It will be there when you come again."),
			Carry("glass", "Carry the empty mirror back to Barnabas and hang it in its frame. It shows the wood behind you, and not you", {"barber-mirror"}, "barber-frame", false),
			Talk("cut", "Let Barnabas look", "barber")};
		d.thanks = "There I am. I had more hair in my mind. Sit down, sit down, on the house, and do not look at the floor.";
		d.change = "Barnabas has his face back, cuts hair by the crossing in Saltglass and sells what he makes from the salt.";
		d.heals = 1;
		q.defs.push_back(d);
	}
	folk.Ask("close-shave", {"You could do with a trim. I could do with a face. Look in my glass: chair, wall, you. And I am standing right here.",
		"It got up on Tuesday, in the middle of a customer, took a towel and walked off through the frame. It has my scissors.",
		"I have shaved three men since then without seeing my hands. They have been very brave. Will you fetch it back, or at least the glass?"});
	folk.Say("shave-1", "", {"Gray hair on the planks, cut very straight. The trail goes downhill, along the houses."});
	folk.Say("shave-2", "", {"A towel, folded with the seam outside. Nobody folds like that who is facing the right way. It points downhill."});
	folk.Say("shave-3", "", {"Two rows of footprints side by side. The left foot is on the right. They go on into the trees, and somebody there is clicking a pair of scissors."});
	folk.Say("barber", "at:close-shave=trail", {"Left-handed. That is how you know it from me. I part my hair on the other side.", "If it offers you a shave, say no."});
	folk.Say("barber", "at:close-shave=glass", {"Without it? Only the glass? Then it will have to come back. It has nowhere else to stand."});
	folk.Say("barber", "at:close-shave=cut", {"Wait. It is putting the towel down. It is looking at the floor. There. There I am. We have both had a difficult week."});
	folk.Say("barber", "done:close-shave done:two-crews", {"The two skippers came in on the same day and asked for the same cut. I have not told either of them."});
	folk.Say("barber", "done:close-shave night", {"We shut at dark. It gets up to things if I leave the lamp on."});
	folk.Say("barber", "done:close-shave", {"There I am. Sit down, sit down.", "You could do with a trim. No, I mean it kindly. I mean it every day."});
	folk.Say("barber", "rain", {"Rain is good for hair. I tell people that. It is not true."});
	folk.Say("barber", "", {"You could do with a trim. I could do with a face.", "Hold still. No? They all say no since Tuesday."});
	q.goods.push_back({"barber", "done:close-shave", "herbs", "Salt and rosemary, in a twist of paper", 14});

	// --- What everybody says ----------------------------------------------------------------------------------------------
	folk.Say("@mirror", "night done:two-crews", {"Count with me. Eighteen, nineteen, twenty, there. I cannot get to bed any more.", "It goes over my bedroom wall once in twenty seconds. I have moved the wedding picture so that it is in the way."});
	folk.Say("@mirror", "ending:keep done:two-crews", {"A light is only a way of saying a name to somebody who is far off. My uncle said that. He was usually wrong."});
	folk.Say("@mirror", "ending:take done:two-crews", {"You look at the light as if you had forgotten which side of it you belong on. It happens on this coast. It is mostly the glass."});
	folk.Say("@mirror", "chose:one-lamp=harbor done:two-crews", {"They came into the harbor side by side at two in the morning. Somewhere past the bar the arguing had turned into the song.", "The small Anna came in at Gannet Head. Four people, no oars, one belt short."});
	folk.Say("@mirror", "chose:one-lamp=sea done:two-crews", {"The small Anna came in down the light like a bead on a string. My sister was on the oar. What there was of the oar.", "The two crews sat out there for six more nights. When they came home, they had one song and one pot."});
	folk.Say("@mirror", "active:two-crews past:two-crews=lens", {"I saw glass up there on the heights. It winked at me. I have put a clean shirt on, one never knows."});
	folk.Say("@mirror", "active:two-crews", {"Astrid wants it lit again? Then somebody will have to carry it. That will be you, I suppose."});
	folk.Say("@mirror", "done:close-shave !done:two-crews", {"Barnabas has his reflection back. It is a better listener than he is."});
	folk.Say("@mirror", "freed:beacon-tower !done:two-crews", {"They have stopped burning coal up there at noon. Now it is dark at night and light by day, like anywhere else. One misses the smell."});
	folk.Say("@mirror", "freed:silver-docks !done:two-crews", {"The docks are free. Now all we need is boats that find them."});
	folk.Say("@mirror", "rain !done:two-crews", {"In the rain the mirrors go blind. It is the only time I comb my hair in peace."});
	folk.Say("@mirror", "!done:two-crews", {"Two boats in one night, both of them called Anna. There is a third. Nobody says so out loud.", "Mind what you see in the glass here. It is usually you. Usually.", "Low water is short. Count out loud.", "We whitewash every spring. The sea prefers the old color."});

	// --- Weapons of the coast ---------------------------------------------------------------------------------------------
	Bounty(q, w, "foam-foot", land, Weapon::FoamRunner, "The Man Who Runs on Foam",
		"Wanted: Sverre Foam-Foot, captain of wreckers. Comes with the wave and goes with it. His wet feet were seen on the grass seaward of this hamlet.",
		OnLand(1573.6f, 4274.6f), {{OnLand(1649.f, 4262.f), "Wet prints on dry grass, two paces apart, then four. Nobody walks like that. They keep to the edge of the cliff, going west to Gannet Head."},
			{OnLand(1682.f, 4224.f), "He has wrung out his socks here. Two ship's sabers have been sharpened on this rock, both at once. There is smoke ahead."}},
		"mirror-foamfoot", "'Low water!' he shouts, to nobody at all, and draws both of them.");
	Commission(q, w, "silver-thread", land, Weapon::SilverThread, "A Thread to Follow", "freed-beacon-tower-smith",
		{{"a reel of silk line", OnLand(1457.f, 5001.f), "lies"}, {"silver off a blind mirror", OnLand(1459.5f, 4609.6f), "cut"}, {"a sailmaker's needle", OnLand(1564.f, 4949.f), "guarded:mirror-needle"}},
		"One needle, one thread, and silver between them. It is not a sword to hit things with. It is a sword to find them again.");
	folk.Ask("silver-thread", {"I grind lenses. But a needle is only a very thin lens that has given up on light, and I have wanted to make one for years.",
		"Silk line: I dropped a reel on the heights south-west of here, running from the bailiffs. Silver: the mirrors in the field out west have gone blind. Scrape one.",
		"And a proper sailmaker's needle, as long as a hand. Some people up the road have one. They sew sacks shut with it, and I did not ask what was in them."});
	Cache(q, w, "moon-pool", land, Weapon::MoonPool, "What the Moon Left Behind",
		{{OnLand(1376.f, 5341.f), "Under the two lines in the salt there is a third, very small: IT FELL IN AT LOW WATER. LOOK FROM THE PALACE TOWARD THE EASTERN CLIFF."},
			{OnLand(1420.f, 5480.f), "A ring of white stones, set by hand. One is missing, on the side of the cliff. Under them: BRING IT HOME DRY."}},
		OnLand(1465.f, 5519.f), "low-tide");
	Marksman(q, w, "gulls-luck", land, Weapon::GullsLuck, "Eight Green Bottles, Less Two", "bottle-man", OnLand(1498.f, 4719.f),
		{{OnLand(1512.f, 4711.f, 2.4f), {}, 0.f, 0}, {OnLand(1514.f, 4716.f, 3.f), {}, 0.f, 0}, {OnLand(1514.f, 4721.f, 2.2f), {}, 0.f, 0}, {OnLand(1511.f, 4727.f, 2.8f), {}, 0.f, 0},
			{OnLand(1516.f, 4713.f, 4.4f), Vec3(0.f, 180.f, 0.f), 6.f, 0}, {OnLand(1516.f, 4724.f, 4.2f), Vec3(0.f, 180.f, 0.f), 5.f, 0}}, 60.f, "wind");
	folk.Ask("gulls-luck", {"The sea brings them back. I only sort them. Green, brown, and the ones with letters in, which I do not read. I look whether they are long.",
		"There were eight on that line. The wind has had two. I pay whoever takes the other six down in one go, from the stone, and I mean pay.",
		"Aim off. The wind here has a mind, and it is not a kind one."});
	folk.Say("bottle-man", "done:gulls-luck done:two-crews", {"One came in last night with a letter from the small Anna. She is already home. I have put it with the long ones."});
	folk.Say("bottle-man", "done:gulls-luck", {"Six out of six. The gull that owned that sling only ever hit me.", "Green, brown, letters. I found one with a tooth in it. I have put it under letters."});
	folk.Say("bottle-man", "", {"The sea brings them back. I only sort them.", "One had a map in it. It was a map of here."});
	RegionTrial(q, w, "far-shore", land, Weapon::FarShore, "The Signal Run", "signal-keeper", TrialKind::Race,
		{OnLand(1598.f, 4640.f), OnLand(1569.f, 4661.f), OnLand(1540.f, 4676.f), OnLand(1514.f, 4659.f), OnLand(1522.f, 4694.f), OnLand(1546.f, 4700.f), OnLand(1576.f, 4690.f)}, "", 45.f);
	folk.Ask("far-shore", {"Red flag, white flag, shirt. When the light was out we ran the signals along the heights on foot, flag to flag, out to the road and back to the tower.",
		"My aunt did it in forty-five. She was carrying a goose. Beat that, and you may have her bow. It was for shooting letters across the strait."});
	folk.Say("signal-keeper", "done:far-shore done:two-crews", {"Now the light does it, and I am out of work. I still hang out the shirt. People get hungry."});
	folk.Say("signal-keeper", "done:far-shore", {"My aunt says the goose slowed her down. She has said that every year since."});
	folk.Say("signal-keeper", "", {"Red flag, white flag, shirt. The shirt means supper.", "I wave to every ship. One waved back, once. It may have been a sail."});
}
} // namespace ab
