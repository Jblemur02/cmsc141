# Status

1 January 2027. The game compiles in Unreal Engine 5.8.4, builds its map, and has been packaged and played on a Windows PC as a Development build. It is not finished: the list below says what is missing.

## In the game now

| Part | State |
|---|---|
| Land | Twelve regions on two shores in one map, without loading screens. **Much smaller than the 60 km² of the design brief** |
| Main story | Both shores, two endings, free roam afterwards |
| Quests | 116 in all twelve regions: the main story, 15 deeds, 42 side quests and 57 errands for a weapon. Every region has one decision that stays, see [Quests.md](Quests.md). **Packaged on the PC on 1 January; some of their places were looked at there, but nobody has played a quest in Unreal yet** |
| Guardians | 24, each with its own mechanic and weapon |
| Weapons | 150, each with its own moves or art, 44 of them ranged |
| Skills | 1,200. 30 abilities of the paths Craft, Reach and Resolve can be bought and do nothing yet |
| Fighting | Light, heavy, guard, parry, riposte, perfect dodge, roll, eight elements, stealth, bows and guns |
| Mounts | Six |
| Outposts | 48 |
| Gear | Twelve armor sets with rarities and upgrades. Armor does not show on the body yet |
| Sounds | All from recordings or modelled voices, see [Sounds.md](Sounds.md) |

## Tested

| What | How | Result |
|---|---|---|
| Rules: fights, guardians, weapons, skills, quests, saves, menus, reachable places | 279 automatic tests on Linux, outside Unreal | All passed at `e3b8543` (1 January) |
| Quests | A test player that takes 111 quests in mixed order, with deaths, reloads and dropped things; the main story from an empty save with both sides of every decision; 36 old saves, on Linux | All can be finished, each pays once |
| Parries, dodges, ripostes | A player who presses at exact moments, at 30, 60 and 144 pictures per second, on Linux | Every parry from 120 ms before a blow to 60 ms after it counted, also in the middle of a swing |
| Compile, asset bake, map, Development package | On the PC, Unreal 5.8.4 | Worked for `afb6a2b`, the version with the quests. Six places in the packaged game ran at 60 frames a second (its cap), slowest frame 17 ms, graphics card at most 47 C. All 407 sounds come from the recordings |
| Parry and riposte in the packaged game | One fight on the starting roof at 60 pictures per second | One parry and one riposte, both worked. **A long fight against several kinds of foes has not been run there** |
| Packaged game with real key presses | New game, walking, jumping, pages, riding, element, sword swings | Worked. The RTX 4080 SUPER stayed at 50 °C with the picture capped at 60 per second |

## Not tested

- A whole play-through of the story in the packaged game
- Saving by hand and loading in the packaged game
- The Shipping package
- Browser play with this version

## Known flaws

- The Crown of Dust looks for pressure plates, and there are none in the open world yet. Everything else about it works
- How hard the quests are for a person is not known. The tests play them with a hero who cannot die or with weakened foes
- Potter's Wheel and Minnow may be too weak
- Bows do not bend when drawn
- Ren's coat clips in some poses, and the Keel Eater's hand snaps once in its climb
- A guardian's title briefly covers him when his fight starts
- The camera can end up behind a signpost
- A white glow shows on Sable's back while galloping
