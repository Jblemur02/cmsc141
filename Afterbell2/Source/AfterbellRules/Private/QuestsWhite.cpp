#include "SourceKit.h"

// White Crown: five choristers and a buried monastery, seven cups, and a chimney that does not smoke. What stands for it in the world is in PlacesWhite.cpp.
namespace ab
{
namespace
{
/** The second half of the deed: the five are back, and could go home, or up once more. */
void OneMore(QuestLog& q)
{
	using namespace kit;
	QuestDef d; d.id = "one-more-hymn"; d.name = "One More Hymn"; d.kind = QuestKind::Deed; d.region = Region::WhiteCrown; d.xp = 450; d.begins = "done:bell-choir";
	const std::vector<Vec3> way = {OnLand(1487.f, -224.f), OnLand(1530.f, -236.f), OnLand(1556.f, -231.f), OnLand(1580.f, -222.f), OnLand(1595.f, -206.4f)};
	d.steps = {Talk("back", "Five singers are back and nobody sings. Ask Abbess Lin why", "abbess"),
		Order("order", "Ring the four hand bells by the lamp in the order of the hymn. It stands in the frost by the pagoda", {"handbell-low", "handbell-high", "handbell-middle", "handbell-breath"}, "Four voices come in at once, and stop. Begin again with the first."),
		Escort("climb", "Walk Marit up to the monastery. Something on the path sings back", "marit", way, {"false-voices"}, "Marit has turned back to the last quiet place on the path. Fetch her there."),
		Decide("page", "Take the last page from its post and give it to Abbess Lin or to Marit", "last-page", "hymn-page")};
	d.change = "The last page of the hymn is in somebody's hands. White Crown sounds different for it."; d.quiet = {"white-chanters"};
	q.defs.push_back(d);
	q.stopDefs.push_back({"winter-door", "The Winter Door", OnLand(1597.f, -201.f, 0.1f), 0.f});

	ChoiceDef c; c.id = "last-page"; c.quest = d.id; c.title = "The last page of the hymn";
	c.question = "Sung by five voices it opens the monastery, and five have to stay and keep it open. Folded into a coat it is only paper, and five families get somebody back before the thaw.";
	ChoiceSide& stay = c.side[0]; stay.id = "stay"; stay.target = "abbess"; stay.act = "Give the page to Abbess Lin";
	stay.text = "They sing it once. The buried house opens to whoever the mountain takes in, and the five stay to keep its stove.";
	stay.said = "Then we sing. From the low note, Marit, dear. Nobody hurry."; stay.on = {LayerOf(Region::WhiteCrown, 4)}; stay.off = {LayerOf(Region::WhiteCrown, 0)}; stay.stop = "winter-door";
	ChoiceSide& home = c.side[1]; home.id = "home"; home.target = "marit"; home.act = "Give the page to Marit";
	home.text = "She folds it away. The five go home to their own stoves, and the monastery stays under its snow.";
	home.said = "I have a daughter who was this high. I will have to ask her how high she is now."; home.on = {LayerOf(Region::WhiteCrown, 5)};
	q.choices.push_back(c);

	FolkBook& f = q.folk;
	const char* const up = "past:one-more-hymn=order open:last-page";
	f.Say("abbess", "at:one-more-hymn=back", {"Five voices, and not one knows where to come in. They wrote the order in the frost by the pagoda, and now they cannot read their own hand. Ring it for them."});
	f.Say("abbess", "at:one-more-hymn=page", {"Travelers freeze on this pass every winter, within sight of that roof. It has nineteen beds and a stove. I only need five people to stay."});
	f.Say("abbess", "active:one-more-hymn", {"I count them every hour. Five. I would like to stop counting, and I would like to hear them."});
	f.Say("abbess", "chose:last-page=stay", {"Nine on the stove list tonight. The mountain sends them up, we write them down, and Agna feeds them.", "Marit's daughter came on the first clear day. She sings flatter than her mother. We have found her a place."});
	f.Say("abbess", "chose:last-page=home", {"I still set out five cups. Then I take four of them in again. Marit comes on the eighth day.", "The house up there keeps. It has been patient longer than I have."});
	f.Say("marit", "at:one-more-hymn=page", {"I was only going to be gone for the evening. My daughter was this high. The abbess is right about the beds. She is always right, and it is always us."});
	f.Say("marit", "active:one-more-hymn", {"The low note is the first. If I am late, everybody is late."});
	f.Say("marit", "chose:last-page=stay", {"We found the stove by the smell. Nineteen beds, all of them made. Somebody expected to be back.", "My daughter walked up. She is this high now. I had my hand a whole head too low."});
	f.Say("marit", "chose:last-page=home", {"She is this high. I had my hand a whole head too low.", "I sing at the washing now. It goes up the hill and comes back with something on top. We do not talk about that."});
	f.Say("tove", "chose:last-page=stay", {"The roof groans on the high note. Bo says it is joining in."});
	f.Say("tove", "chose:last-page=home", {"The neighbors ask for the high note at weddings. I give them half of it. The rest is up there."});
	f.Say("agna", "chose:last-page=stay", {"Soup for nine, soup for twelve. I have never been so needed in my life. I burn it a little, so that they do not get used to it."});
	f.Say("agna", "chose:last-page=home", {"I am back at my own table. It is exactly as loud as I remembered. I went and sat in the shed for a while."});
	f.Say("bo", "chose:last-page=stay", {"There is a bell in there with no tongue. They said it is mine."});
	f.Say("bo", "chose:last-page=home", {"I breathe at home now. My mother says I do it too loudly."});
	f.Say("sunna", "chose:last-page=stay", {"Four hundred and eleven steps to the woodpile and back. I count them so that nobody else has to."});
	f.Say("sunna", "chose:last-page=home", {"I counted my children. Still three. I counted again, because I liked it."});
	f.Say("handbell-breath", "", {"You swing it, and nothing. Behind you somebody breathes in."});
	f.Say("porter", "done:warm-bread chose:last-page=stay", {"I carry the bread uphill now as well. It goes up warm and I come down singing. Do not tell anyone."});
	f.Say("porter", "done:warm-bread chose:last-page=home", {"Five more doors on my round. Marit pays in eggs. I do not like eggs, and I will never say so."});
	const char* const order = "Bring the ice last, if you can. It is not that it melts. It loses interest.";
	f.Say("smith-white", "active:cold-forged chose:last-page=stay", {order, "They asked me for a hinge for the big door. Nobody has asked for that hinge in sixty years. I had one lying here."});
	f.Say("smith-white", "active:cold-forged chose:last-page=home", {order, "Sunna hums while she fetches water, and the blows fall in time with it. I have ruined two knives. They are very even."});
	f.Say("smith-white", "active:cold-forged", {order});
	f.Say("smith-white", "chose:last-page=stay", {"They asked me for a hinge for the big door. Nobody has asked for that hinge in sixty years. I had one lying here."});
	f.Say("smith-white", "chose:last-page=home", {"Sunna hums while she fetches water, and the blows fall in time with it. I have ruined two knives. They are very even."});
	f.Say("pilgrim-01", "ending:keep", {"Two sets of prints came down the pass, side by side. I put a stake next to them. I do not know why."});
	f.Say("pilgrim-04", "freed:snow-shelf", {"The shelf is empty. Nobody drops snow on us on purpose now, only the mountain, and it means nothing by it."});
	f.Say("@white", "night", {"Close the door. The dark is no trouble. The draft is."});
	f.Say("@white", "rain", {"Rain up here is only snow that has given up."});
	f.Say("@white", "chose:last-page=stay !ending:take", {"There is a light in the monastery. My grandfather always said so, and we were very kind to him about it.", "I slept up there when the pass closed. Somebody had warmed the bed with a stone. I kept the stone."});
	f.Say("@white", "chose:last-page=home !ending:take", {"Of an evening you hear them through the walls, one here, one there. It still comes out as one song.", "The monastery is quiet. The five are not. I know which I would rather live next to."});

	// They stand where they live. Marit walks ahead of nobody, and the abbess is always there first.
	for (const char* id : {"marit", "tove", "agna", "bo", "sunna"}) { f.Only(id, "done:bell-choir"); }
	f.Stand("abbess", up, OnLand(1599.6f, -207.4f), 160.f);
	f.Stand("marit", "chose:last-page=stay", OnLand(1602.f, -212.f), 200.f); f.Stand("marit", up, OnLand(1595.f, -206.4f), 30.f); f.Stand("marit", "chose:last-page=home", OnLand(1476.6f, -293.f), 60.f);
	f.Stand("tove", "chose:last-page=stay", OnLand(1602.6f, -209.f), 200.f); f.Stand("tove", "chose:last-page=home", OnLand(1470.f, -258.f), 60.f);
	f.Stand("agna", "chose:last-page=stay", OnLand(1606.f, -213.f), 230.f); f.Stand("agna", "chose:last-page=home", OnLand(1512.f, -292.6f), 90.f);
	f.Stand("bo", "chose:last-page=stay", OnLand(1601.f, -215.f), 160.f); f.Stand("bo", "chose:last-page=home", OnLand(1496.f, -291.f), 90.f);
	f.Stand("sunna", "chose:last-page=stay", OnLand(1598.f, -214.f), 120.f); f.Stand("sunna", "chose:last-page=home", OnLand(1528.f, -275.4f), 180.f);
	f.Sound("chose:last-page=stay", OnLand(1602.f, -211.f), "song", 23.f, 6000.f);
	f.Sound("chose:last-page=home dusk", OnLand(1496.f, -280.f), "song", 31.f, 6000.f);
	// The stay is paid with a bed, the going home with a kettle.
	q.goods.push_back({"marit", "chose:last-page=home", "herbs", "Marit's cough tea, which works on everything", 22});
}

/** Lost Verse. Her mother's patrol went out on the longest night with a staff of chimes, so that people would hear where they were. */
void SevenCups(QuestLog& q)
{
	using namespace kit;
	QuestDef d; d.id = "seven-cups"; d.name = "Seven Cups"; d.giver = "ebba"; d.region = Region::WhiteCrown; d.xp = 450; d.gift = Weapon::LostVerse;
	d.steps = {Wait("dark", "Wait for the night by the last stakes above Ebba's table", "night", OnLand(1531.f, -318.f), 700.f),
		Hunt("tracks", "Follow the old footprints past the stakes. They have not filled in seven winters", {"track-1", "track-2", "track-3", "track-4"}, "borrowed-coats", "They have gone back into the snow. Go to the ring again."),
		Carry("staff", "Carry the chime staff out of the ring and down to Ebba", {"chime-staff"}, "ebba")};
	d.thanks = "That is my mother's knot on the grip. Keep the staff. It wants somebody who is still walking about."; d.change = "Six cups are washed and put away. The footprints above the village have filled with snow."; d.on = {LayerOf(Region::WhiteCrown, 6)}; d.off = {LayerOf(Region::WhiteCrown, 1)};
	q.defs.push_back(d);

	FolkBook& f = q.folk;
	f.Ask("seven-cups", {"Seven cups. I know there is only me. Sit down anyway, there is always one too many.", "I set the stakes along the pass, so that people find the road under the snow. My mother did it before me.", "On the longest night she went out with six men and a staff of chimes, so that we would hear them.",
		"I do hear them. Not by day. Go up past the last stake when it is dark, and tell me whether I can stop."});
	f.Say("ebba", "at:seven-cups=dark", {"Not by day. By day it is only snow. Sit by the stakes until the lamps are lit."});
	f.Say("ebba", "active:seven-cups", {"You found where they went off the road? No, tell me when you know the end of it. I have had plenty of beginnings."});
	f.Say("ebba", "done:seven-cups night", {"I heard nothing tonight. I sat up for it. Then I slept until noon."});
	f.Say("ebba", "done:seven-cups", {"One cup. It looked wrong for a week, and then it looked like a cup.", "I put a stake at the ring. People ask what it is for. I say, so that you do not step on anybody.", "Red cloth on a stake means road. No cloth means that the wind wanted it more."});
	f.Say("track-1", "", {"Seven pairs of boots, one behind the other. Snow has fallen on them for seven winters and has not stayed."});
	f.Say("track-2", "", {"Here they changed places. The one with the smallest boots goes in front now."});
	f.Say("track-3", "", {"They stopped and shared a loaf. There are seven crusts in a row. Nobody has eaten the seventh."});
	f.Say("track-4", "", {"A ring, backs to the wind. No tracks lead out of it. Something is standing in it now, in their coats."});
}

/** A house that is only a roof this winter. */
void ThirdChimney(QuestLog& q)
{
	using namespace kit;
	QuestDef d; d.id = "third-chimney"; d.name = "The Third Chimney"; d.giver = "halvard"; d.region = Region::WhiteCrown; d.xp = 350;
	const std::vector<Vec3> way = {OnLand(1547.f, -258.6f), OnLand(1543.f, -252.f), OnLand(1531.f, -250.f), OnLand(1523.f, -249.f)};
	d.steps = {Wait("still", "Wait by the buried house behind the tea house until the wind drops", "calm", OnLand(1545.f, -262.f), 900.f),
		Use("dig", "Dig where the snow is warm", {"warm-snow-1", "warm-snow-2", "warm-snow-3"}),
		Escort("down", "Bring Grandfather Nilo down to Halvard. He has sworn that he can walk", "nilo", way, {"thin-wolves"}, "Nilo has gone back to his roof. He says he only wanted to look at it. Go and get him.")};
	d.thanks = "Fourteen."; d.change = "The third chimney on the north side smokes again. Nilo leaves the door open, whatever the weather."; d.on = {LayerOf(Region::WhiteCrown, 7)}; d.off = {LayerOf(Region::WhiteCrown, 2)};
	q.defs.push_back(d);

	FolkBook& f = q.folk;
	f.Ask("third-chimney", {"Eleven, twelve, thirteen. I count the chimneys every morning. A house that smokes is alive.", "There ought to be fourteen. Old Nilo, on the north side. Nothing since the night before last, and all you can see of him is his roof.", "Wait until the wind drops before you dig. What you take out in a wind, it puts back."});
	f.Say("halvard", "at:third-chimney=down", {"Is that him? Is he complaining? If he complains, he is well."});
	f.Say("halvard", "active:third-chimney", {"Thirteen. I counted again. Dig where it is warm. Somebody has to be under the warm part."});
	f.Say("halvard", "active:hoarfang", {"Not the big one over the door first. Everybody takes that one, and then stands under it.", "Fourteen. I have said it out loud all morning. People have asked me to stop."});
	f.Say("halvard", "rain", {"Rain puts out the lazy ones first. Nine. No, ten, she has only gone to fetch wood."});
	f.Say("halvard", "done:third-chimney", {"Fourteen. I have said it out loud all morning. People have asked me to stop.", "Two of them smoke badly. I know whose. I say nothing. I look up while I am saying it."});
	f.Only("nilo", "past:third-chimney=dig");
	f.Say("nilo", "at:third-chimney=down", {"I was not buried. I was inside. There is a difference, and I will explain it to you on the way down."});
	f.Say("nilo", "done:third-chimney rain", {"Rain. On snow. I am leaving the door open, so that it can see I am in."});
	f.Say("nilo", "done:third-chimney", {"I burned the table on the first day, and the chair on the second. Then I sat on the floor and was angry at the chair.", "Halvard waves at my chimney every morning. I wave back with the lid."});
	f.Stand("nilo", "done:third-chimney", OnLand(1546.f, -259.4f), 200.f);
	q.goods.push_back({"nilo", "done:third-chimney", "herbs", "Whatever hung from Nilo's rafters", 22});
}
/** The weapons of the Crown that nobody tells a long story about. */
void Sources(QuestLog& q, const World& w)
{
	using namespace kit;
	constexpr Region here = Region::WhiteCrown;
	FolkBook& f = q.folk;
	Bounty(q, w, "white-hare", here, Weapon::WhiteHare, "The Hare with Purses",
		"Nine purses gone since the first snow. Nobody seen. Hare prints under every window, as long as a hand. The last ones begin south-east of here, in the snow past the bell.",
		OnLand(1484.f, -252.f),
		{{OnLand(1455.f, -205.f), "Hare prints. The toes point to the village, but the snow is kicked the other way. This hare walks backward, to the south."},
			{OnLand(1430.f, -190.f), "The prints stop at a stone and go on beside it. Behind the stone lie an empty purse and a candle end. Hares do not need candles. South-west, downhill."}},
		"white-hare", "He takes his feet off first. They are carved, with a strap. He puts them side by side in the snow, and then he looks at you.");
	q.defs.back().thanks = "Nine purses, and a dagger that nobody misses."; q.defs.back().change = "Nine purses hang on the board in White Crown. Eight have been fetched.";
	f.Ask("cold-forged", {"Anybody can forge hot. It is the cold that has to be let in slowly, like a cat.", "I need ice that the sun has never seen, from under the slope behind Ebba's table. And a rope that has held somebody. There is one high up, east of the bell.", "And the chain of the bread sledge. The wardens have it."});
	Commission(q, w, "cold-forged", here, Weapon::ColdForged, "Let the Cold In", "smith-white",
		{{"ice that has seen no sun", OnLand(1530.f, -330.f), "dig"}, {"a rope that has held somebody", OnLand(1520.f, -130.f), "climb"}, {"the chain of the bread sledge", OnLand(1429.f, -269.f), "guarded:chain-wardens"}},
		"The chain is in the hilt, the rope is round it, and the ice has gone. That is how you know that it is in there.");
	Cache(q, w, "blue-vein", here, Weapon::BlueVein, "A Vein of Blue",
		{{OnLand(1560.f, -300.f), "A hair of blue in the ice, as thin as thread. By day you lose it after two steps. It runs uphill, to the north."},
			{OnLand(1572.f, -297.f), "Here the blue is as wide as a finger, and somebody has followed it with a knife. The scratches go on uphill. A small moon is cut beside them."}},
		OnLand(1585.f, -298.f), "night");
	q.defs.back().thanks = "The vein runs into a disc, and the disc comes loose in your hand."; q.defs.back().change = "The ice above the village is white all the way through now.";
	f.Ask("hoarfang", {"An icicle over a door is a chimney the wrong way round. I take them down before they come down.", "There are six on the tea house. Six marks, from the stone, and no gun. Look up at the mountain and you will see why no gun."});
	const auto Ice = [](float x, float y, float z) { return Vec3(x, y, z) * kM; };
	Marksman(q, w, "hoarfang", here, Weapon::Hoarfang, "Six Icicles", "halvard", OnLand(1540.f, -262.f),
		{{Ice(1532.2f, -275.4f, 268.f), {}, 0.f, 0}, {Ice(1537.4f, -274.2f, 268.f), {}, 0.f, 0}, {Ice(1534.3f, -279.6f, 265.2f), {}, 0.f, 0}, {Ice(1541.6f, -277.4f, 265.2f), {}, 0.f, 0}, {Ice(1542.2f, -283.4f, 265.2f), {}, 0.f, 0}, {Ice(1529.6f, -273.5f, 265.2f), {}, 0.f, 0}},
		55.f, "silent");
	q.defs.back().thanks = "Six, and the mountain did not even turn over. Here. I am too old for the string."; q.defs.back().change = "The door of the tea house is safe until the next frost.";
	f.Ask("quiet-summit", {"On a floor anybody can stand. Here the hill pushes as well, so you have to ask it first.", "Six wardens come to my ring and do not bow. Three times two. Go in from the top, be polite to the slope, and be rude to them."});
	RegionTrial(q, w, "quiet-summit", here, Weapon::QuietSummit, "Three Times Two", "brida", TrialKind::Fight, {OnLand(1498.f, -330.f)}, "slope-ring", 150.f);
	q.defs.back().thanks = "You asked the hill first. I saw it. These are for hands that ask."; q.defs.back().change = "The ring on the slope is empty. Brida bows to it all the same.";
	f.Say("brida", "active:quiet-summit", {"Uphill foot first. If you fall, fall to the top. It is shorter."});
	f.Say("brida", "night", {"I wrestle the door shut every night. It is two falls to one, for the door."});
	f.Say("brida", "done:quiet-summit chose:last-page=stay", {"The monastery has asked me to teach the guests to fall. Nineteen beds and a slope. They need it.", "I bowed to you on your way out. You were busy looking at your hands."});
	f.Say("brida", "done:quiet-summit", {"I bowed to you on your way out. You were busy looking at your hands."});
}
} // namespace

void QuestsWhite(QuestLog& q, const World& w)
{
	OneMore(q);
	SevenCups(q);
	ThirdChimney(q);
	Sources(q, w);
}
} // namespace ab
