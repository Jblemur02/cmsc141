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
| Skills | 1,200. All 120 abilities do something, and for each one a test fails when its effect is taken away. **The thirty of Craft, Reach and Resolve have not been seen in Unreal yet** |
| Fighting | Light, heavy, guard, parry, riposte, perfect dodge, roll, eight elements, stealth, bows and guns |
| Mounts | Six |
| Outposts | 48 |
| Gear | Twenty armor sets with rarities and upgrades, twelve of the regions and eight of the old schools. All 80 pieces show on his body, with fittings at +3, +6 and +10. Each place can show the piece worn, another one he owns or his own clothes |
| Sounds | All from recordings or modelled voices, see [Sounds.md](Sounds.md) |

## Tested

| What | How | Result |
|---|---|---|
| Rules: fights, guardians, weapons, skills, quests, saves, menus, reachable places | 326 automatic tests on Linux, outside Unreal | All passed on the commit that wrote this line (1 January) |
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

- How hard the quests are for a person is not known. The tests play them with a hero who cannot die or with weakened foes
- Ren's coat clips in some poses
- A white glow showed on Sable's back while galloping. The blade on Ren's back was the cause as far as the code tells, and it no longer glows there. Nobody has looked at it in Unreal since
- Left Alt with Space no longer opens the menu of the window on Windows. That is written but untried
