# Change the game

## How it fits together

The rules in `Source/AfterbellRules` run the whole game and know nothing about Unreal. Each frame, Unreal hands them the buttons and the time that passed. They answer with where everyone stands, what was hit, what to draw and what to play. This is why the game can be tested without Unreal.

Unreal does the rest: `AAbHero` with custom Character Movement modes, a spring arm and camera manager, `AAbStage` for characters, light and sound, `AAbTile` for each square of the world, `UAbHost` for saves, streaming and fast travel.

## Change numbers in the editor

Everything below is a data asset in `Content/Afterbell/Data`. Changes take effect the next time you press Play, and `Setup.ps1` never overwrites them.

| Asset | What you can change |
|---|---|
| `DA_Tuning` | Parry window, input buffer, dodge, hit stop, movement speeds, grip, camera distance and angle |
| `Attacks/` | Damage, reach and timing of each attack, plus an optional montage |
| `Weapons/` | Attack list, transformation, mastery goals |
| `Bosses/`, `Foes/` | Health, guard, speed, pauses, attacks |
| `DA_Encounters` | Which foes stand where |
| `DA_Presentation` | Light, fog and colour of each region, extra Niagara effects |
| `DA_Skills` | Read only. Change `Afterbell-Skills.json` and run `Setup.ps1` |

To get the original values back, delete the asset and run `Setup.ps1`.

## Replace the characters with animated ones

The characters are built from moulded parts that the rules pose, so the game needs no animation files. To use a real one:

1. Make a Blueprint from `AbHero` and give its Mesh a skeletal mesh and an animation blueprint. The built-in Ren then hides.
2. Drive the animation blueprint with the Gameplay Tags on the hero, such as `State.Gait.*` and `State.Act.*`, or with the `OnGait` event.
3. Put a montage in each attack asset and add the notify state *Afterbell Hit Window* to it, one for each blow. The game then takes the blow's timing from the animation. Without the notify, it uses the times in the asset.
4. Add Motion Warping windows to the montages. The hero supplies three targets: `Ledge`, `Vault` and `Finisher`.
5. Set the Blueprint as the default pawn in a Blueprint of `AbGameMode`.

The rules move the hero, so turn root motion off in montages that travel, or keep the travel small.

## Change the world

Buildings and land are described in `Source/AfterbellRules/Private/Layout.cpp` and `Terrain.cpp`. Run the tests after a change, because they check that every route can still be climbed. Then run `.\Scripts\Setup.ps1 -RebuildMap`.

You can also place your own actors in the map. Before you do, follow the note at the end of `.gitignore`, so that Git keeps them.

## Saves

The game has three slots and a backup of each. They are in `Afterbell\Saved\SaveGames` beside a Development build, or in `%LOCALAPPDATA%\Afterbell\Saved\SaveGames` for a Shipping build. Exported saves go to `Saved\Afterbell\Export` and to the clipboard.
