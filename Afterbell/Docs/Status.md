# Status

The game's rules are complete and tested. The Unreal project is complete as source, but **it has never been compiled, opened, packaged or streamed**. It was written on a Linux machine without Unreal. The first `Setup.ps1` on a Windows PC will probably show a few compile errors to fix.

## Stage by stage

*Rules* means it is written and passes its tests outside Unreal. *Unreal* means the project code for it is written but untested.

| Stage | Contents | Rules | Unreal |
|---|---|---|---|
| 1 | Three routes through Crownreach, first shrine, first skill, the Bellkeeper, his glaive, save and reload | Done, tested | Written, untested |
| 2 | Drowned Harbor, Porcelain Regent, streaming, wall runs, air dash and flight, all six skill paths | Done, tested | Written, untested |
| 3 | Cedar Vale, Ash Steps, White Crown, Hanging Court, twelve bosses with their weapons and transformations | Done, tested | Written, untested |
| 4 | Side quests, mastery, rematches, both endings, free roam | Done, tested | Written, untested |
| 5 | Windows package | - | Scripts written, never run on Windows |
| 6 | Browser play | - | Link, code and one-player limit tested, see below. Never tried with the game |

## What was tested

| Test | What it covers | Result |
|---|---|---|
| `test_skills` | All 600 skills, 738 links, gates, prices, refunds, 600-point total | 1,960 checks passed |
| `test_combat` | Buffer, parry, guard, dodge, all weapons, all bosses | 374 passed |
| `test_effects` | The 60 abilities | 110 passed |
| `test_routes` | Simulated runs along the routes, climbs, corners and returns | 32 passed |
| `test_world` | Ground, walls, reachable places and squares | 15,765 passed |
| `test_story` | Quests, both endings, saving in the middle of a quest | 268 passed |
| `test_progress`, `test_game` | Levels, rewards given once, death, fast travel, old and damaged saves | 84 passed |
| `test_screens` | Menus, maps, options and key changes with mouse, keyboard and gamepad | 311 passed |
| `test_figure`, `test_tables`, `test_lens` | Characters, data tables, camera | 479 passed |
| `test_sound` | Every sound and piece of music | 1,252 passed |

The same tests ran again with memory and undefined-behaviour checks, and found nothing.

Other checks:

- The rules also compile with a Windows compiler (MinGW). Those Windows programs were not run.
- The Unreal code passed a syntax check against simple stand-ins for Unreal's headers. That catches typing mistakes. It does not show that the code compiles in Unreal.
- The asset script ran against a stand-in built from Epic's published Python reference. That checks names, not results.
- The PowerShell scripts ran on Linux with fake versions of Unreal and Windows commands.
- The browser link ran against Epic's real signalling server and player page for UE5.8, with a stand-in for the game. A wrong code was refused, a second player was turned away, and the place was free again after the first player left. No picture was streamed.

## Tests that could not run here

- Compiling the editor and game, and the automation tests `Afterbell.Assets` and `Afterbell.Saves`
- Cooking and packaging, Development and Shipping
- Offline start, New Game, Continue, graphics settings, pause and quit in the packaged program
- Frame rate, memory use and loading while crossing the world
- Anything about how the game looks or sounds inside Unreal
- Streaming: picture, sound, mouse capture, gamepad, reconnecting, and parry timing with delay

[Build.md](Build.md#check-the-packaged-game) lists how to check the packaged game.

## Still needs work in the editor

| What | Now | To finish |
|---|---|---|
| Characters | Moulded parts posed by code. They match the reference's shape, not its detail | Sculpted characters, skeletons and cloth |
| Animation | Poses made by code. The slots for montages and Motion Warping are ready but empty | Montages for Ren, the weapons and the bosses |
| Effects | Glow, streaks and smoke drawn by the project's own materials | Niagara systems. The slots are ready |
| Land | Static mesh squares | Nothing required. Unreal's Landscape tools are not used |
| Light | Values for each region, chosen without seeing them in Unreal | Adjust `DA_Presentation` by eye |
| Sound | Made by code, no voices | Recorded sound and voice, if wanted |
| Difficulty | Tuned by simulated fights | Play it and adjust `DA_Tuning` and the boss assets |
