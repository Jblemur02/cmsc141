# Quests, choices and where the weapons come from

Written by `tool_quests` from the tables of the game. Do not edit it by hand: change `Source/AfterbellRules/Private/Quests*.cpp` and run the tool again.

| Region | Main | Deed | Side quest | Bounty | Commission | Cache | Marks | Trial | Rack |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Crownreach | 1 | 1 | 7 | 1 | 1 | 1 | 1 | 0 | 4 |
| Cedar Vale | 0 | 1 | 6 | 1 | 1 | 1 | 1 | 1 | 4 |
| Drowned Harbor | 0 | 1 | 4 | 1 | 1 | 1 | 1 | 1 | 4 |
| The Ash Steps | 0 | 2 | 3 | 1 | 1 | 1 | 1 | 1 | 4 |
| White Crown | 0 | 2 | 3 | 1 | 1 | 1 | 1 | 1 | 4 |
| The Hanging Court | 0 | 2 | 3 | 1 | 1 | 1 | 1 | 0 | 4 |
| Reed Delta | 0 | 1 | 2 | 1 | 1 | 1 | 1 | 1 | 4 |
| Ochre Expanse | 0 | 1 | 3 | 1 | 1 | 1 | 1 | 1 | 4 |
| Basalt March | 0 | 1 | 2 | 1 | 1 | 1 | 1 | 1 | 4 |
| Orchard of Names | 0 | 1 | 2 | 1 | 1 | 1 | 1 | 1 | 4 |
| Mirror Coast | 0 | 1 | 2 | 1 | 1 | 1 | 1 | 1 | 4 |
| Stillwater Reach | 1 | 1 | 5 | 1 | 1 | 1 | 1 | 0 | 4 |
| **All** | **2** | **15** | **42** | **12** | **12** | **12** | **12** | **9** | **48** |

## Crownreach

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Main | `last-ferry` | The Last Ferry | the story | 1. Follow the ferry to the docks, or go wherever you like<br>2. Defeat a guardian and take its weapon<br>3. Ring five regional bells. A bell wakes once a guardian of its region has fallen<br>4. Cross to the Hanging Court<br>5. Defeat the Gate Sculptor<br>6. The Ferryman is not here. Read the passenger list that hangs by his gate<br>7. Cross the aqueduct to the second shore<br>8. Ring the five bells of the second shore. One guardian of each region is enough to wake its bell<br>9. Take the road to the lake. One gate has opened in the Basalt March and one on the Mirror Coast<br>10. Defeat the Archivist and the Keeper of Fares<br>11. Search the archive in three places<br>12. Read the first manifest at the press on the Reading Terrace<br>13. Take the ledger home on the return ferry<br>14. Face the Last Ferryman in the Hanging Court<br>15. Answer the Ferryman | 900 experience | The ferry has gone. |
| Deed | `roof-key` | The Courier's Wager | Pell, courier | 1. Reach the ferry gate before Pell<br>2. Use the key on the hall roof west of the tower | 450 experience, Courier Knives | The courier's hall is open: a stair, a skylight and a rope onto the west roofs. |
| Side quest | `three-cats` | Three Cats | Asha, lamp-keeper | Find Asha's cats on the roofs | 300 experience, one more healing charge | Asha's lamp travels with you: one more healing charge. |
| Side quest | `north-watch` | The Watch Has Turned | Captain Ivo | Clear the north lane | 300 experience | The lane patrols are gone from Crownreach. Those who were in the way there do not come back. |
| Side quest | `short-by-three` | Short by Three | Quartermaster Sol | Take back three cases of bolts from the lane patrols | 300 experience, Watch Crossbow | A Watch Crossbow is signed out in your name. The quartermaster sells bolts and shot. |
| Side quest | `fold-hounds` | The Other One | Market shepherd | End the two hounds past the east lane | 300 experience, Shepherd's Sling | The shepherd's sling is yours. Stones lie everywhere. Those who were in the way there do not come back. |
| Side quest | `leaking-kettle` | The Kettle Still Leaks | Traveler from the Steps | Find the gunsmith on the Ash Steps, near the shrine | 150 experience | The gunsmith of the Ash Steps will talk to you. |
| Side quest | `pells-seal` | Everywhere but Up | begins by itself (done:roof-key) | 1. Open the courier's box on the roof of the old hall<br>2. Read the three letters that lie on top<br>3. Bring the seal to Pell by the shrine wall, or to Captain Ivo's gate book at the north gate | 450 experience | The courier's seal is in use again. Walk the city, and see whose hand it is in. |
| Side quest | `blank-stone` | The Blank Stone | Toma, seal-cutter | 1. Look at the three strange seals: two in the lane behind the market, one at the tea house<br>2. Tell Toma what is behind the sealed doors<br>3. Wait for the night by the tea house. Whoever pressed the last seal will come back to look at it<br>4. Speak to the boy at the tea house<br>5. Walk with Nao to Toma's bench, past the watch<br>6. Hand Toma his tools: the chalk to draw, the gouge to cut, the needle for the mistake | 250 experience, Seal Cutter | Nao is back at the bench, and eleven doors have lost their seals. On a cushion lies a child's seal with one mistake in it. |
| Bounty | `watchmans-rest` | The Man Who Counts | Take the notice | Follow the trail and end Halmar the Toll-Taker | 100 experience, Watchman's Rest | Halmar the Toll-Taker is dead, and the notice is down. |
| Commission | `ten-nails` | Ten Good Nails | Smith Oru | 1. Find ten boat nails, the old bell leather and a bag of canal sand<br>2. Bring it all to Smith Oru | 100 experience, Ten Nails | Ten Nails, made to measure by Smith Oru. |
| Cache | `gutter-star` | A Star in the Gutter | whoever finds a sign | Find what the signs lead to | 100 experience, Gutter Star | The box is empty now, and the signs lead nowhere. |
| Marks | `roof-sparrow` | Tin Sparrows | Hisa, fruit | Hit all 6 marks in 50 seconds from the stone. | 100 experience, Roof Sparrow | The marks still hang there for Hisa's next guest. |
| Rack | `lantern-quay` | Lantern Quay | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Dockhand's Friend | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `potters-yard` | Potters' Yard | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Potter's Wheel | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `east-tollhouse` | East Tollhouse | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Customs Blade | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `lion-gate` | Lion Gate | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Lion's Answer | The rack is empty. A free place can be traveled to and has people in it |

**Choice `pell-seal`, in `pells-seal`: One seal, one hand** The courier's seal opens every gate to paper. It is entered under one name only, and whoever presses it into the gate book first will keep it.

- `pell`: Put the seal back into Pell's bag. Two hundred letters go out again, and his hall will be a stop on your road. The turned watch stays where it is. One can travel there from now on.
- `captain`: Press the seal into the gate book. Nine sealed pardons go out tonight, and the market post comes home. The letters stay in their box.

## Cedar Vale

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Deed | `blind-spirit` | By Sound Alone | Tam, blind-guide | Whistle to lead the blind spirit back to the shrine | 450 experience | The spirit keeps the shrine road. The Veiled no longer hunt in the Vale. Those who were in the way there do not come back. |
| Side quest | `mill-rope` | A Rope over the Gorge | Orla, miller | Bring the iron hook from the crag | 300 experience | A rope and a footbridge cross the gorge by the mill. |
| Side quest | `nine-bells` | Nine Bells | Vale hunter | Track and end the hound with nine bells | 300 experience | The hounds have left the Vale road. Those who were in the way there do not come back. |
| Side quest | `yew-stave` | A Straight Piece of Yew | Vale bowyer | Bring the split yew down from the crags | 300 experience, Yew Longbow | The Yew Longbow is strung for you. The bowyer sells arrows. |
| Side quest | `snare` | The Snare | Corin, woodward | 1. Drive the poachers from the stag on the west rim<br>2. Cut the three ropes that hold him<br>3. Stand still and let the stag come to you | 450 experience, Bracken | Bracken runs free. He clears fallen trees and crosses the long trunks over both cuttings. Those who were in the way there do not come back. |
| Side quest | `spirit-road` | What the Bell Is For | Tam, blind-guide | 1. Sit by the shrine until night, and listen where it goes<br>2. Find the three places where the spirit turns back: on the road, in the north, and among the gates<br>3. Ask the cedar monk what the road was like before<br>4. Take the spirit's cord. Tie it to the small bell by the shrine, or hang it in the last gate | 450 experience | The shrine bell of the Vale has been answered. Go up there at night, and listen for what is different. |
| Side quest | `third-reed` | The Third Reed | Isko, with three reeds | 1. Set the reeds: the low one by the shrine road, the high one on the crag north of it, the last between the gates<br>2. Go back to Isko and wait for the wind<br>3. Something answers the reeds. Keep Isko on his feet<br>4. Ask Isko what he heard | 250 experience, Pilgrim's Reed | Three reeds stand in the Vale, and play when the wind comes over the gorge. Isko has stopped walking. |
| Bounty | `velvet-antler` | The Man in the Stag's Head | Take the notice | Follow the trail and end the man in the stag's head | 100 experience, Velvet Antler | The deer of the Vale keep what grows on them. The board by the shrine is empty. |
| Commission | `timber-debt` | A Debt in Timber | Etta, axe-smith | 1. Find the woodcutters' pay book, a wedge of heartwood and a whetstone from the crag<br>2. Bring it all to Etta | 100 experience, Timber Debt | Twelve years of debt went up the chimney of the axe-smith's forge. The woodcutters wave at the smoke. |
| Cache | `nest-thief` | Four Stones for Four Eggs | whoever finds a sign | Find what the signs lead to | 100 experience, Nest Thief | The swifts are back on the pagoda. They have kept one of the stones. |
| Marks | `hinds-leap` | Five Wooden Hinds | Yuki, who beats the bushes | Hit all 5 marks in 45 seconds from the stone. No gun, and two misses are allowed. | 100 experience, Hind's Leap | The wooden hinds still hang by the pagoda. Yuki is carving a sixth. It has a cross face. |
| Trial | `root-and-branch` | Root and Branch | Cedar monk | Light the lamps in the order you are shown, within 100 seconds | 100 experience, Root and Branch | Your time is scratched into the stone. Somebody will try to beat it. |
| Rack | `beech-blind` | Beech Blind | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Woodpecker | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `rope-mill` | Rope Mill | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Saprunner | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `stag-crossing` | Stag Crossing | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Forked Path | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `hollow-cedar` | Hollow Cedar | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Widow Pine | The rack is empty. A free place can be traveled to and has people in it |

**Choice `vale-spirit`, in `spirit-road`: A cord with three knots** While its cord hangs on the shrine bell, it hears the road and walks it, and the Veiled keep away. Without the cord it can go where it was going when it lost its way.

- `keep`: Tie the cord to the small bell. It will walk the shrine road every night and light the lamps. You can travel to the gorge gate at the end of its round. One can travel there from now on.
- `go`: Hang the cord in the last gate. The bell will be silent, but for once a night. Pilgrims will come to hear that. The Veiled will stand in the north wood again.

## Drowned Harbor

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Deed | `tide-lamps` | Five Lamps at Low Tide | Mara, dockmaster | Light all five dock lamps before the tide returns | 450 experience | The docks are lit and a new pier is open. |
| Side quest | `name-boards` | Something to Bury | Net mender | Recover three name boards from the wrecks | 300 experience, a place to travel to | The net mender's boat runs between the Harbor and Crownreach. |
| Side quest | `beacon` | The Keeper's Wolf | Hedda, keeper's widow | 1. Take the lamp oil from the wrecked skiff on the shore<br>2. Wade the drowned causeway at low tide and light the beacon<br>3. Stand still and let the wolf come to you | 450 experience, Rill, a place to travel to | The beacon burns and the outer pier is open. Rill crosses the shallows and the salt bars as if they were dry. |
| Side quest | `short-oil` | Oil for One Light | Mara, dockmaster | 1. Wipe the salt off the plates under three of the tide lamps<br>2. Stand on the quay by the old light until night, and see what comes in<br>3. A skiff has struck in the dark, and something is wading after the skipper. Hold the quay<br>4. Carry the last cask to the quay light, or to the store of the tide lamps | 450 experience | There is one cask of oil less in the Drowned Harbor. Stand on the quay after dark, and see where it burns. |
| Side quest | `three-wicks` | Three Wicks Out | Sabo, who trims wicks | 1. Carry the burning lamp over the flats to the red wick. Do not let anybody jog your arm<br>2. Swim out along the crooked jetty at low water. The white wick and the last one stand on sandbars there<br>3. Wait on the quay for high water, and for whoever can use it<br>4. Speak to the pilot who has come in | 250 experience, Wicklighter | Three wicks burn in the channel, red, white and one more. The pilot boat Heron lies at the quay. |
| Bounty | `crab-claws` | Old Pinch | Take the notice | Follow the trail and end Old Pinch | 100 experience, Crab Claws | Old Pinch breaks nothing any more. The boats in the harbor still have all their nails. |
| Commission | `sounding-lead` | How Deep It Is | Ulla, who casts lead | 1. Find lead from the ruined tower, the chain men's chain and sand that has seen no sun<br>2. Bring it all to Ulla | 100 experience, Sounding Lead | The lead-caster of the harbor has measured the quay for the first time since the flood. It has sunk by the breadth of a hand. |
| Cache | `eelgrass` | Three Strands | whoever finds a sign | Find what the signs lead to | 100 experience, Eelgrass | The plaits on the flats have come undone. The tide has done that, or somebody who has what they wanted. |
| Marks | `flotsam` | Return to Sender | Bero, who washes bottles | Hit all 5 marks in 50 seconds from the stone. They have an order. | 100 experience, Flotsam | Clean bottles hang on the strings over the flats. Bero has written back. |
| Trial | `sea-wall` | Forty-One Places | Hollis, warden of the wall | Beat three waves in 180 seconds | 100 experience, Sea Wall | Hollis has gone home. The stone still stands in the gap, for whoever wants to know what comes with the sea. |
| Rack | `salt-pier` | Salt Pier | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Rust Tide | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `tar-sheds` | Tar Sheds | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Tar Heel | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `tide-chain` | Tide Chain | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Harbor Rope | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `north-arsenal` | North Arsenal | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Broadside | The rack is empty. A free place can be traveled to and has people in it |

**Choice `harbor-oil`, in `short-oil`: One cask until the spring** The quay light would bring in whoever is still out there. The five lamps are for those who are not coming. There is oil for one or for the other.

- `living`: Fill the quay light. The big light burns, and boats come in at night. You can travel to the quay. The five tide lamps go dark. One can travel there from now on.
- `dead`: Give it to the five lamps. The five boats keep their lights, and what walks out of the sea will stay with them. The quay is dark, and the living wait for morning.

## The Ash Steps

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Deed | `lower-streets` | Clear the Lower Streets | Foreman Dace | 1. Climb the furnaces and open three vents<br>2. Send the trapped workers to the shrine | 450 experience | The lower road is clear and an ore rope runs above it. |
| Deed | `heat-for-one` | Heat for One | begins by itself (done:lower-streets) | 1. Foreman Dace is staring at his furnaces. Ask him what is wrong now<br>2. Carry the last two baskets of coke to the valve house between forge and mold shed<br>3. Hold the valve house while the pressure climbs. Husks go to whatever is warm<br>4. One main, two wheels. Turn the one for the forge or the one for the mold oven | 450 experience | One fire burns on the Steps. The other place is cold, and everybody knows whose hand it was. |
| Side quest | `stolen-tools` | Three Husks, One Hammer | Smith Ketil | Take back the tools by the ore tracks | 300 experience, a place to travel to | The ore lift climbs to the Upper Step. Those who were in the way there do not come back. |
| Side quest | `dry-powder` | Dry Powder | Gunsmith Hanae | Take the powder back on the west road. Two of them carry muskets | 300 experience | The gunsmith sells shot, and a Gate Musket to whoever can pay for one. Those who were in the way there do not come back. |
| Side quest | `steady-hands` | Steady Hands | Pilar, burn nurse | 1. Bring the jar of willow salve down from the second step. It is glass, so do not fall<br>2. Walk Joss down to the soot-marked widow. He wants to tell her himself<br>3. Hear what the widow has to say | 250 experience, Tongs of Mercy | Joss has the use of both hands. On the seventh day he splits the widow's wood with them, badly. |
| Bounty | `flint-chorus` | Lamps Without a House | Take the notice | Follow the trail and end the two who carry false lamps | 100 experience, Flint Chorus | The road is dark at night again, and nobody walks off it. |
| Commission | `foundry-bell` | A Bell for One Hand | Smith Ketil | 1. Find the clapper of the burst bell, a mule's shoulder strap and a bag of furnace sand<br>2. Bring it all to Smith Ketil | 100 experience, Foundry Bell | Foundry Bell, made to measure by Smith Ketil. |
| Cache | `smoke-needle` | Under the Smoke | whoever finds a sign | Find what the signs lead to | 100 experience, Smoke Needle | The smoke behind the third furnace hides nothing any more. It goes on trying. |
| Marks | `cinder-kite` | Six Lost Kites | Gunsmith Hanae | Hit all 6 marks in 50 seconds from the stone. | 100 experience, Cinder Kite | Six kites have gone back to six children. One of them had not noticed yet. |
| Trial | `redline` | The Ore Run | Tilde, ore runner | Reach all 6 flags in 60 seconds | 100 experience, Redline | Tilde runs with nothing on her mind, and is a second slower. |
| Rack | `slag-watch` | Slag Watch | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Clinker | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `coal-ramp` | Coal Ramp | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Coal Finch | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `chain-furnace` | Chain Furnace | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Furnace Tongue | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `black-crucible` | Black Crucible | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Slag Splitter | The rack is empty. A free place can be traveled to and has people in it |

**Choice `ash-heat`, in `heat-for-one`: There is coke for one fire** The hearth keeps eleven people in work, and cracks if it goes cold. The oven keeps forty years of molds from cooling in a night, and they burst if they do. Nobody will die of either.

- `crew`: Turn the wheel of the forge. The hearth stays lit and the crew stays on the Steps. By morning Master Gerrit's molds have cooled, and cracked.
- `molds`: Turn the wheel of the mold oven. The molds cool slowly and stay whole. By morning the hearth has cracked, and the crew has to look for other work.

## White Crown

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Deed | `bell-choir` | The Missing Choir | Abbess Lin | Follow the singing and find five choristers | 450 experience | The monastery lamp burns and a bell anchor hangs above the pass. |
| Deed | `one-more-hymn` | One More Hymn | begins by itself (done:bell-choir) | 1. Five singers are back and nobody sings. Ask Abbess Lin why<br>2. Ring the four hand bells by the lamp in the order of the hymn. It stands in the frost by the pagoda<br>3. Walk Marit up to the monastery. Something on the path sings back<br>4. Take the last page from its post and give it to Abbess Lin or to Marit | 450 experience | The last page of the hymn is in somebody's hands. White Crown sounds different for it. Those who were in the way there do not come back. |
| Side quest | `warm-bread` | While It Is Warm | Pass porter | Carry the bread to the path-keeper while it is warm | 300 experience, a place to travel to | The path-keeper's cairn is a new resting place on the pass. |
| Side quest | `seven-cups` | Seven Cups | Ebba, snow-marker | 1. Wait for the night by the last stakes above Ebba's table<br>2. Follow the old footprints past the stakes. They have not filled in seven winters<br>3. Carry the chime staff out of the ring and down to Ebba | 250 experience, Lost Verse | Six cups are washed and put away. The footprints above the village have filled with snow. |
| Side quest | `third-chimney` | The Third Chimney | Halvard, sweep | 1. Wait by the buried house behind the tea house until the wind drops<br>2. Dig where the snow is warm<br>3. The wolves have smelled a warm house. Drive them off his doorstep<br>4. Nilo is on his roof and complaining. Tell Halvard | 350 experience, 80 silver | The third chimney on the north side smokes again. Nilo leaves the door open, whatever the weather. |
| Bounty | `white-hare` | The Hare with Purses | Take the notice | Follow the trail and end the White Hare | 100 experience, White Hare | Nine purses hang on the board in White Crown. Eight have been fetched. |
| Commission | `cold-forged` | Let the Cold In | Gudrun, snow smith | 1. Find ice that has seen no sun, a rope that has held somebody and the chain of the bread sledge<br>2. Bring it all to Gudrun | 100 experience, Cold Forged | Cold Forged, made to measure by Gudrun. |
| Cache | `blue-vein` | A Vein of Blue | whoever finds a sign | Find what the signs lead to | 100 experience, Blue Vein | The ice above the village is white all the way through now. |
| Marks | `hoarfang` | Six Icicles | Halvard, sweep | Hit all 6 marks in 55 seconds from the stone. No gun, and two misses are allowed. | 100 experience, Hoarfang | The door of the tea house is safe until the next frost. |
| Trial | `quiet-summit` | Three Times Two | Brida, wrestler | Beat three waves in 150 seconds | 100 experience, Quiet Summit | The ring on the slope is empty. Brida bows to it all the same. |
| Rack | `snow-shelf` | Snow Shelf | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Crustbreaker | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `wool-camp` | Wool Camp | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Hearthguard | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `choir-post` | Choir Post | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Choir String | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `avalanche-wall` | Avalanche Wall | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Drift Gate | The rack is empty. A free place can be traveled to and has people in it |

**Choice `last-page`, in `one-more-hymn`: The last page of the hymn** Sung by five voices it opens the monastery, and five have to stay and keep it open. Folded into a coat it is only paper, and five families get somebody back before the thaw.

- `stay`: Give the page to Abbess Lin. They sing it once. The buried house opens to whoever the mountain takes in, and the five stay to keep its stove. One can travel there from now on.
- `home`: Give the page to Marit. She folds it away. The five go home to their own stoves, and the monastery stays under its snow.

## The Hanging Court

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Deed | `old-bridge` | Raised from Below | Mason's ghost | Turn the three winches under the aqueduct | 450 experience | The old bridge reaches the Hanging Court. |
| Deed | `unpaid` | Unpaid | begins by itself (done:old-bridge) | 1. The bridge is up and the masons have not gone. Ask the mason's ghost what they are waiting for<br>2. Wait at the masons' bench until it is dark enough for them to hold a pen<br>3. Keep the Court's men away from the bench until all thirty-one names are written<br>4. Take the roll from the bench. Lay it on the heel stone, or wash it in the basin | 450 experience | Thirty-one names have been settled at the foot of the bridge, one way or the other. |
| Side quest | `three-names` | Names in the Stone | Scribe of the Court | Find three carved names | 300 experience, a place to travel to | The names are back in the wall. They will carry you to the bridge head. |
| Side quest | `tap-twice` | Tap Twice | Ondrej, arch inspector | 1. Tap the three marked stones on the arch in the order in which they were laid<br>2. Tell Ondrej how the arch sounded<br>3. Go across the arch ahead of Ondrej. He has not set foot on one for nine years<br>4. He is standing at the end of the channel, above the gap. Hear what he says | 250 experience, Archwalker | Three lamps burn on the arch that Ondrej has passed. He eats his bread up there now, in the middle. |
| Side quest | `a-bucket-full` | A Bucket Full | Arne, water boy | 1. Carry the full bucket from the well to the hook under the masons' bench<br>2. Something has followed the drops back to the well. Clear the path, or he will never dare to walk it<br>3. Arne will not leave the well until somebody says that it was enough. Tell him | 350 experience, 8 salvage | A bucket stands under the masons' bench. It is always full, and there is no ring under it. |
| Bounty | `pendulum` | Every Eleventh Step | Take the notice | Follow the trail and end the man with the bell weight | 100 experience, Pendulum | Nothing swings on the south slope. The dents are there for good. |
| Commission | `sky-measure` | The Depth of Nothing | Hesk, hinge smith | 1. Find a hazel shaft, a mason's plumb line and Hesk's brass rule<br>2. Bring it all to Hesk | 100 experience, Sky Measure | Sky Measure, made to measure by Hesk. |
| Cache | `falling-seal` | It Fell Through | whoever finds a sign | Find what the signs lead to | 100 experience, Falling Seal | The seal has stopped falling. |
| Marks | `updraft` | Five Lamps over the Gap | Agda, lamplighter | Hit all 5 marks in 60 seconds from the stone. Mind the wind. | 100 experience, Updraft | Five lamps burn over the gap, and Agda has an evening off. |
| Rack | `kite-perch` | Kite Perch | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Kite Tail | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `cloud-winch` | Cloud Winch | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Winch Key | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `suspended-yard` | Suspended Yard | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Air Loom | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `crown-vault` | Crown Vault | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Crown of Dust | The rack is empty. A free place can be traveled to and has people in it |

**Choice `masons`, in `unpaid`: Thirty-one names on one roll** Cut into the bridge, the names are the masons' pay, and hold them here beside it for good. Washed off the page, nothing holds them, and nobody will ever know who built it.

- `names`: Lay the roll on the heel stone. They cut their names into the bridge, all thirty-one. They are paid at last, and they stay to look at it.
- `rest`: Wash the roll in the basin. The ink goes off into the water. The bridge stands without a name on it, and the masons may lie down.

## Reed Delta

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Deed | `delta-water` | Water for the Market | Doro, miller | 1. Step onto a lantern raft at the quay and ride it over three weirs to the sluice<br>2. Free the three gate wheels: one on the towpath, two up the steps on the walk above the gates<br>3. The men who sell the river have heard the wheels. Hold the sluice head and keep the gate boy on his feet<br>4. Two gates can hold, not three. Turn the market wheel or the terrace wheel<br>5. Tell the miller where his water goes | 600 experience | The mill turns and the river is not for sale. Water has woken in the race behind the miller's yard. Those who were in the way there do not come back. |
| Side quest | `delta-sandals` | All Left Feet | Pim, who oils the wheel | 1. Take the twelfth sandal out of the mill wheel. There is a plank on the river side<br>2. Three more lie along the bank between the market hall and the second weir. Find out where they come from<br>3. Footprint, hole, footprint. They lead up to the second weir. Speak to whoever made them<br>4. Bring his sack of left sandals to Pim at the mill, before he throws them in one by one | 250 experience, Millrace | Twelve left sandals ride the mill wheel, and it runs without a sound. Basko lights the lamps on the weirs again. |
| Side quest | `delta-paces` | Forty Paces | Ansa, levee clerk | 1. Carry two baskets of clay from the pit to the leak in the heron stretch, beside the crossroads<br>2. Sit by the fresh clay until night, and see who keeps this stretch<br>3. Speak to the man on the bank<br>4. The name board lies in the channel north of the road. Bring it back to his stretch<br>5. Tell the clerk how Heron is spelled | 350 experience, a place to travel to | The Heron stretch has its name back and a lamp on it. You can rest there, and travel to it. |
| Bounty | `weir-teeth` | Only the Livers | Take the notice | Follow the trail and end Marten, poacher | 100 experience, Teeth of the Weir | Marten, poacher is dead, and the notice is down. |
| Commission | `rainsong` | Something for the Rain | Smith Wenna | 1. Find black reed for the ribs, the silk of a kite and a brass pin<br>2. Bring it all to Smith Wenna | 100 experience, Rainsong | Rainsong, made to measure by Smith Wenna. |
| Cache | `rice-knife` | After the Last Hen | whoever finds a sign | Find what the signs lead to | 100 experience, Rice Knife | Somebody will follow the same signs one day and find an open box. |
| Marks | `sleeping-bird` | Do Not Wake the Bird | Lieke, float maker | Hit all 6 marks in 60 seconds from the stone. No gun, and two misses are allowed. | 100 experience, Kingfisher | The marks still hang there for Lieke's next guest. |
| Trial | `both-banks` | Both Banks | Gijs of the near bank | Reach all 6 flags in 60 seconds | 100 experience, Twin Banks | Children play at being you round the stone. |
| Rack | `eel-rack` | Eel Rack | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Minnow | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `dye-barges` | Dye Barges | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Blue Spindle | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `flood-locks` | Flood Locks | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Lockjaw | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `heron-fort` | Heron Fort | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Egret | The rack is empty. A free place can be traveled to and has people in it |

**Choice `delta-gates`, in `delta-water`: Two gates can hold, not three** The beam is cracked. The low gate has to stay down, or the village swims. What is left will lift one more: the eel beds and the market, or the terraces and the seed rice.

- `market`: Turn the market wheel. The eels live, and the night market lights its lamps again. The upper terraces stay dry this year.
- `terraces`: Turn the terrace wheel. The levee families keep their seed rice, and next year with it. The market stays dark.

## Ochre Expanse

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Deed | `nine-drivers` | Nine Drivers | Zeynab, who sets out cups | 1. Read the knots in the drivers' flags, from mast to mast across the salt, and find where the nine stopped<br>2. Look under the seat of the lead cart<br>3. Nobody sells a mule with a brand. Ride behind the seven and drive them over the pan, into the pen below the bazaar<br>4. One of them is no mule. Stand still by the pen and let the dun horse come to you<br>5. The ledger is off the lead mule. Give it to Zeynab, whose man wrote it, or to Idris, whose name is in it | 600 experience, Flint | The nine are accounted for. The road south is open, and Flint, who led them, now leads you. Those who were in the way there do not come back. |
| Side quest | `first-cart` | The First Cart South | Sefu, driver | 1. Walk beside Sefu's cart, down to the salt and past the two bends<br>2. Say goodbye to Sefu | 250 experience, Road Carbine | A cart has gone south and come back. Now everybody says that they were going to do it anyway. |
| Side quest | `road-end` | Where the Road Stops | Halima, outrider | 1. Tie her three red cloths to the masts on the far side of the road: the tall one, the split one and the one that leans<br>2. Stand by the leaning mast and wait for the wind to lift all three<br>3. Go where the three cloths point, to the place where the road stops<br>4. Somebody left a lance here, standing up. Bring it to Halima | 250 experience, Long Road | Three red cloths show the way to where the road stops. Halima rides out there in the mornings and comes back pleased. |
| Side quest | `one-for-us` | One for Us | Maro, salt raker | 1. Bring two of the baskets made of salt from the great ring to the scale. They are only salt, and one blow makes crumbs of them<br>2. Teach the scale to say forty: first the bread, then the small stone, and the big one last<br>3. Tell Maro what the scale says | 350 experience, a place to travel to | The rakers have a stall of their own on the salt, and a lamp on it that can be seen from the road. |
| Bounty | `grey-pack` | She Only Has to Whistle | Take the notice | Follow the trail and end Basma of the gray pack | 100 experience, Dune Wolf | Basma of the gray pack is dead, and the notice is down. |
| Commission | `left-step` | A Step to the Left | Smith Nadira | 1. Find a serving tray, clear sand and a driver's brass bell<br>2. Bring it all to Smith Nadira | 100 experience, Brass Mirage | Brass Mirage, made to measure by Smith Nadira. |
| Cache | `sandglass` | When Nothing Moves | whoever finds a sign | Find what the signs lead to | 100 experience, Sandglass | The box is open. A mouse has looked into it. |
| Marks | `six-jars` | Six Cracked Jars | Rafiq, water seller | Hit all 6 marks in 60 seconds from the stone. Mind the wind. | 100 experience, Oasis | The marks still hang there for Rafiq's next guest. |
| Trial | `three-shifts` | Three Shifts of Shade | Kaveh, who rents out shade | Beat three waves in 150 seconds | 100 experience, Shade Seeker | The stone still asks everybody who passes. |
| Rack | `dry-well` | Dry Well | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Well Diver | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `salt-pens` | Salt Pens | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Salt Wind | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `caravan-arch` | Caravan Arch | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Caravan Guard | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `sun-bastion` | Sun Bastion | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Sun Disk | The rack is empty. A free place can be traveled to and has people in it |

**Choice `ochre-ledger`, in `nine-drivers`: One ledger** Idris sold the drivers' road for three hundred. It is written here. The same three hundred has fed the bazaar since the wells sank. Zeynab has set out nine cups every morning.

- `widow`: Give it to Zeynab. She learns what nine men cost, and who was paid. The bazaar will need another kettle.
- `elder`: Give it to Idris. The kettle stays hot, and he will know that you know. Zeynab gets her road back, and no reason.

## Basalt March

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Deed | `two-hands` | Two Hands' Width | Otto, foreman | 1. Ride down the shafts and turn the three screw props on the ledges beside them, the lowest first<br>2. Take the new lift rope from the rack in Rimside, down the rim lift, to the winch at the second shaft<br>3. Hold the winch while Jonna splices the rope. Hammering carries, and the west ramp has heard it<br>4. Carry the last timber on the pit floor to the caravan's gallery, or to the quarrymen's tunnel<br>5. Stand still at the foot of the second shaft. The lift comes down, and somebody with horns is in it | 450 experience, Slate | The goods lift runs from the ledge to the floor, the west ramp is quiet, and one of the two galleries is a short cut for good. Those who were in the way there do not come back. |
| Side quest | `last-shift` | The Last Shift | Corneel, no hat | 1. Walk out along the arm of the great crane beside the stalls and take the flat hat off its hook<br>2. Bring Corneel his hat<br>3. Wait at the lift head until it is dark. A shift ends at night<br>4. Ring the shift out on all three bells: the rim, the ledge below it and the floor of the second shaft<br>5. Tell Corneel that the last car is up | 250 experience, Liftmaster | Every night three bells ring the shift out in the Long Drop, one after the other. |
| Side quest | `newest-name` | The Newest Name | Berta, letter cutter | 1. Read the newest name in the column of those who left, across the road<br>2. Follow the chalk along the road to the lake<br>3. Walk Anke back to her mother<br>4. Cut one more line in the column below her name. She dictates | 300 experience, 80 silver | Anke's name stays on the column, with one line more than anybody else's. Those who were in the way there do not come back. |
| Bounty | `black-glass` | The Glazier | Take the notice | Follow the trail and end Brun the Glazier | 100 experience, Black Glass | Brun the Glazier is dead, and the notice is down. |
| Commission | `stone-heart` | Something to Kneel Behind | Imke, smith of the rim | 1. Find a slab of bed rock, a drum hoop and the mule harness<br>2. Bring it all to Imke | 100 experience, Stone Heart | Stone Heart, made to measure by Imke. |
| Cache | `fault-reader` | Where It Hums | whoever finds a sign | Find what the signs lead to | 100 experience, Fault Reader | The box is empty now, and the signs lead nowhere. |
| Marks | `high-tension` | Six Coins on a Line | Dirk, tests ropes | Hit all 6 marks in 55 seconds from the stone. Mind the wind. | 100 experience, High Tension | The marks still hang there for Dirk's next guest. |
| Trial | `column-break` | Two Hundred and Eleven | Pock, counts columns | Climb past all 6 flags in 90 seconds | 100 experience, Column Break | The stone still stands, for whoever thinks he is faster. |
| Rack | `lava-shelf` | Lava Shelf | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Quarry Tooth | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `mallet-works` | Mallet Works | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Trip Hammer | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `split-ravine` | Split Ravine | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Rift Line | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `anvil-keep` | Anvil Keep | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Anvil Song | The rack is empty. A free place can be traveled to and has people in it |

**Choice `last-timber`, in `two-hands`: One timber, two roofs** Everybody is out of both. The floor will move again tonight, and the roof without a timber comes down: on sixty bales, or on forty envelopes of winter pay.

- `goods`: Set it in the caravan's gallery. The bales come up to Rimside. The winter pay stays under the stone, and the crew works until spring for bread.
- `pay`: Set it in the quarrymen's tunnel. Forty people get their winter. The caravan has crossed the salt for nothing, and stays to carry stone.

## Orchard of Names

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Deed | `four-hundred-lines` | Four Hundred Lines | Brannoc, register keeper | 1. Read the village register, beside its keeper in the market<br>2. Take down five name tablets: four on the root bridges over the market, one on the roof of the school<br>3. The wax men in the market have stopped standing still. Keep them off the register<br>4. Fetch the grafted tablet from the foot of the great tree and give it to the woman whose line it shall be<br>5. Wait at the register for dusk. Brannoc reads all of it aloud, and somebody has to turn the lamp up<br>6. Something with tufted ears has come down from the great tree. Go to it on foot, and slowly | 450 experience, Veil | The register is whole and is read aloud at dusk. The wax men are gone from the square, the grove is in leaf, and the well with the tree in it gives water again. Those who were in the way there do not come back. |
| Side quest | `last-fan` | The Last Fan | Fedor, fan-maker | 1. Find the leaves Fedor's wife hid for him: at the school door, behind the sap press, in the ring of five trees, on Roll-Call Hill<br>2. Set the four leaves on the ribs of the fan in the order of her year. Fedor may still know where it began<br>3. Wait with Fedor until there is wind. He will not open a fan in still air<br>4. Let Fedor open the fan | 300 experience, Memory Leaf | Fedor's shop has its banners out again, and he knows you when you come by. Most days. |
| Side quest | `what-deer-eat` | What the Deer Eat | Joost, who minds the saplings | 1. Whistle for your mount and drive three deer out of the saplings, along the terrace and into the pen at its north end<br>2. Tie Joost's three bells to the strings round the saplings<br>3. Tell Joost it is done | 220 experience, one more healing charge | The deer are in the pen on the terrace, and the bells round the saplings ring when the wind goes through them. |
| Bounty | `hooked-moon` | The Hooked Moon | Take the notice | Follow the trail and end the Night Pruner | 100 experience, Pruner's Moon | The Night Pruner is dead, and the notice is down. |
| Commission | `honeycomb` | Something Sticky | Hinge-smith Pia | 1. Find a comb of old wax, resin from a name tree and the chapel hinge<br>2. Bring it all to Hinge-smith Pia | 100 experience, Honeycomb | Honeycomb, made to measure by Hinge-smith Pia. |
| Cache | `seed-vault` | The Clean Seed | whoever finds a sign | Find what the signs lead to | 100 experience, Seed Vault | The signs still point, and there is nothing at the end of them. |
| Marks | `mourner` | Seven Quiet Bells | Perpetua, hired mourner | Hit all 7 marks in 60 seconds from the stone. No gun, and two misses are allowed. | 100 experience, Mourner | The marks still hang there for Perpetua's next guest. |
| Trial | `last-basket` | The Last Basket | Cornelis, foreman | Beat three waves in 150 seconds | 100 experience, Blood Plum | Your time is scratched into the stone. Somebody will try to beat it. |
| Rack | `plum-blind` | Plum Blind | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Plum Rain | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `sap-house` | Sap House | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Sap Tap | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `root-chapel` | Root Chapel | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Rook's Nest | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `briar-manor` | Briar Manor | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Briar Rose | The rack is empty. A free place can be traveled to and has people in it |

**Choice `last-line`, in `four-hundred-lines`: One line, two women** The tablet says Ilka Marren, and grown into it, in a smaller hand: Ruth. The register has one empty line. One was lost and wants to be found. One has lived as her for eleven years.

- `found`: Give it to the woman at the well. Ilka Marren is written in, and can be called home to the house she was born in. The other keeps her own old name, Ruth, and the well.
- `stayed`: Give it to the woman at the loom. The line stays with the one who nursed the mother and kept the house. The other takes a new name, and plants a tree for it.

## Mirror Coast

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Deed | `two-crews` | Two Crews | Astrid, light-keeper | 1. Go to Tobin at the top of the keepers' way, above the cove, and wait with him for low water<br>2. Tobin counts the water. Run the keepers' way along the cliff and over the stones to Jorunn's crew at the fallen light<br>3. Carry the lens up the tower in three parts: from Bertil's boat, from a boat by the road, from the gallery below the cliff edge<br>4. Somebody would like the coast to stay dark. Keep the wreckers off the tower<br>5. Wait for night with the two crews, round their one fire below the tower<br>6. Carry the last jar of oil up the tower and fill one of the two lamps | 450 experience | The light on the heights turns every night and is seen from three regions. Two crews keep the road to the Silver Docks, and nobody lies in wait below Gannet Head. Those who were in the way there do not come back. |
| Side quest | `key-without-door` | The Key Without a Door | Sidonie, sailmaker | 1. Read what Sidonie's father wrote last, at the foot of the Dark Light<br>2. Wait on the plateau until dusk, when the sun is low enough for the mirrors<br>3. Turn the three mirrors so that the last sun runs from one to the next. Sidonie knows how he did it<br>4. The light stands on one stone in the wall of the Dark Light. See what is behind it<br>5. Bring it to Sidonie | 300 experience, Lighthouse Key | A lamp stands at the door of the Dark Light, where nothing can climb to it, and Sidonie has turned her chair round. |
| Side quest | `close-shave` | A Close Shave | Barnabas, barber | 1. Follow what Barnabas's reflection has left behind it, from the edge of Saltglass down into the wood<br>2. Carry the empty mirror back to Barnabas and hang it in its frame. It shows the wood behind you, and not you<br>3. Let Barnabas look | 220 experience, one more healing charge | Barnabas has his face back, cuts hair by the crossing in Saltglass and sells what he makes from the salt. |
| Bounty | `foam-foot` | The Man Who Runs on Foam | Take the notice | Follow the trail and end Sverre Foam-Foot | 100 experience, Foam Runner | Sverre Foam-Foot is dead, and the notice is down. |
| Commission | `silver-thread` | A Thread to Follow | Lens-grinder Matteo | 1. Find a reel of silk line, silver off a blind mirror and a sailmaker's needle<br>2. Bring it all to Lens-grinder Matteo | 100 experience, Silver Thread | Silver Thread, made to measure by Lens-grinder Matteo. |
| Cache | `moon-pool` | What the Moon Left Behind | whoever finds a sign | Find what the signs lead to | 100 experience, Moon Pool | Somebody will follow the same signs one day and find an open box. |
| Marks | `gulls-luck` | Eight Green Bottles, Less Two | Wenzel, who picks up bottles | Hit all 6 marks in 60 seconds from the stone. Mind the wind. | 100 experience, Gull's Luck | The marks still hang there for Wenzel's next guest. |
| Trial | `far-shore` | The Signal Run | Hanneke, signal-keeper | Reach all 6 flags in 45 seconds | 100 experience, Far Shore | Children play at being you round the stone. |
| Rack | `tern-rock` | Tern Rock | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Ternwing | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `silver-docks` | Silver Docks | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Quicksilver | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `beacon-tower` | Beacon Tower | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Beacon Glass | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `tidal-palace` | Tidal Palace | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Mirror Guard | The rack is empty. A free place can be traveled to and has people in it |

**Choice `one-lamp`, in `two-crews`: Oil for one side** One jar fills one lamp for one night. On the harbor side, two crews could row home before morning. On the sea side, a third boat is still out, with four people and no light to steer by.

- `harbor`: Fill the harbor lamp. Two crews row home tonight, nine days late. The small Anna has to find the coast by the stars, and it will take her longer.
- `sea`: Fill the sea lamp. The small Anna can steer for it and be in by morning. The two crews stay on the grass with their one fire until there is more oil.

## Stillwater Reach

| Kind | Id | Name | Begins with | What one does | Reward | What stays |
|---|---|---|---|---|---|---|
| Main | `boat-owes` | What the Boat Still Owes | the story | 1. Cross the aqueduct to the second shore<br>2. Ring the five bells of the second shore. One guardian of each region is enough to wake its bell<br>3. Take the road to the lake. One gate has opened in the Basalt March and one on the Mirror Coast<br>4. Defeat the Archivist and the Keeper of Fares<br>5. Search the archive in three places<br>6. Read the first manifest at the press on the Reading Terrace<br>7. Take the ledger home on the return ferry | 900 experience | The ledger lies in the Hanging Court, open at your page. Somebody has ruled a line under it. |
| Deed | `who-paid` | Who Paid | Yori, copyist | 1. Find the caller of numbers at the rails, where Callers' Row meets the spit<br>2. Swim out to the low barge left of the causeway, and carry the clock key up the landing steps to the works in the terminal<br>3. The clock strikes, and the collectors hear it. Hold the doors of the terminal, and Ysolde with them<br>4. Ring the closing bell and tell them, or turn the wheel to the next number and let them wait<br>5. See to the lamp by the ticket windows. It wants oil, or it wants to go out<br>6. Then the lamp by the far benches<br>7. Then the last one, by the doors | 450 experience | The collectors have left the shore road, and the terminal is what you made of it. Those who were in the way there do not come back. |
| Side quest | `list-index` | The Index | part of last-ferry | Pull the three index drawers in the street of lists in the clerks' order: year, shore, hour | 150 experience | The index gives a shelf and a page. The shelf is empty. The page was signed out by the Archivist himself. |
| Side quest | `list-roof` | The Drying Loft | part of last-ferry | Climb the archive roofs and take down the page that hangs in the far counting room | 150 experience | The page is a copy. The clerk left one line out and wrote beside it: not mine to know. |
| Side quest | `list-boat` | The Box in the Paper Barge | part of last-ferry | Swim out to the paper barge below the terrace and bring its box to the copyist's table | 150 experience | Receipts, seven years of them, all for one fare. Somebody has gone on paying for the same crossing. |
| Side quest | `lost-coin` | The Coin That Comes Back | Griet, net mender | 1. Swim out with the coin to the lamp over the deep place, and let it go there<br>2. Wait at the net racks of the Strandline for the morning<br>3. Follow the wet feet from the shore. They went back without the coin<br>4. Bring the bag of returned fares to Griet | 250 experience, Lost Fare | Nobody puts the fares back in the nets of the Strandline. Griet ties the coins in, one to a knot, and they ring. Those who were in the way there do not come back. |
| Side quest | `number-212` | The Shoe in the Queue | Fenna, number 4,113 | 1. Stand in for number 4,112 behind his shoe, at the rails, until the evening number is called<br>2. Ask at the lit window in Callers' Row, where the road comes in, what has become of 4,112<br>3. Carry Agnes's bowl of soup down to Fenna at the rails, and mind the lid<br>4. Tell Fenna that he is asleep | 300 experience, one more healing charge | Two people eat supper together in Callers' Row, and one of them has stopped looking at the door. |
| Bounty | `debt-collector` | One Place, Sold Eleven Times | Take the notice | Follow the trail and end Rutger Full-Sum | 100 experience, Debt Collector | Rutger Full-Sum is dead, and the notice is down. |
| Commission | `boatwright` | An Oar With an Edge | Ansgar, boatwright | 1. Find an ash pole, a handful of copper nails and a pot of pitch<br>2. Bring it all to Ansgar | 100 experience, Boatwright | Boatwright, made to measure by Ansgar. |
| Cache | `paper-crane` | Cranes That Do Not Migrate | whoever finds a sign | Find what the signs lead to | 100 experience, Paper Crane | The box is open. A mouse has looked into it. |
| Marks | `final-witness` | What She Saw | Zilla, watches the bell | Hit all 6 marks in 60 seconds from the stone. No gun, and two misses are allowed. | 100 experience, Final Witness | The marks still hang there for Zilla's next guest. |
| Rack | `reed-lookout` | Reed Lookout | 8 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Night Watch | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `pilgrim-pens` | Pilgrim Pens | 12 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Broken Yoke | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `ledger-hall` | Ledger Hall | 16 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Bookbinder | The rack is empty. A free place can be traveled to and has people in it |
| Rack | `perimeter-wall` | Perimeter Wall | 22 guards | Take it from its rack beside the strongbox, unseen or when the place is free | Pale Margin | The rack is empty. A free place can be traveled to and has people in it |

**Choice `queue`, in `who-paid`: Four thousand tokens, one boat** It departs when full, it takes one fare, and it is not coming for them. They could be told tonight. Or a number could be called, as on every evening, in a warm hall with soup.

- `tell`: Ring the closing bell and tell them. They go home, those who still have one. The terminal empties, and the lamps go out behind them.
- `call`: Turn the wheel to the next number. They stay, warm and fed and one step nearer. The hall stays lit. Nobody has lied to them who did not lie before.
