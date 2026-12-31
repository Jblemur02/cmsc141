# Status

31 December 2026. The game compiles in Unreal Engine 5.8.4, builds its map, and has been packaged and played on a Windows PC as a Development build. It is not finished: the list below says what is missing.

## In the game now

| Part | State |
|---|---|
| Land | Twelve regions on two shores in one map, without loading screens. **Much smaller than the 60 km² of the design brief** |
| Main story | Both shores, two endings, free roam afterwards |
| Side quests | Being written, region by region |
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
| Rules: fights, guardians, weapons, skills, quests, saves, menus, reachable places | 179 automatic tests on Linux, outside Unreal | All passed at `93a41f7` (31 December) |
| Parries, dodges, ripostes | A player who presses at exact moments, at 30, 60 and 144 pictures per second, on Linux | Every parry from 120 ms before a blow to 60 ms after it counted, also in the middle of a swing |
| Compile, asset bake, map, Development package | On the PC, Unreal 5.8.4 | Worked for `cc05479`. All 407 sounds were imported from the recordings; nobody has listened to them in the packaged game yet |
| Parry and riposte in the packaged game | One fight on the starting roof at 60 pictures per second | One parry and one riposte, both worked. **A long fight against several kinds of foes has not been run there** |
| Packaged game with real key presses | New game, walking, jumping, pages, riding, element, sword swings | Worked. The RTX 4080 SUPER stayed at 50 °C with the picture capped at 60 per second |

## Not tested

- A whole play-through of the story in the packaged game
- Saving by hand and loading in the packaged game
- The Shipping package
- Browser play with this version

## Known flaws

- Three weapons cannot be found yet: Crown of Dust, Boatwright and Seed Vault
- Potter's Wheel and Minnow may be too weak
- Bows do not bend when drawn
- Ren's coat clips in some poses, and the Keel Eater's hand snaps once in its climb
- A guardian's title briefly covers him when his fight starts
- The camera can end up behind a signpost
- A white glow shows on Sable's back while galloping
