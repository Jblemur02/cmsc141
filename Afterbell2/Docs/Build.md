# Building Afterbell

## What you need

- Windows 11, a graphics card with DirectX 12 and about 40 GB of free disk space
- Unreal Engine 5.8 from the Epic Games Launcher. The project was compiled with 5.8.4
- Visual Studio 2022 or newer with *Game development with C++* and a Windows SDK

## Make the game

Run these in PowerShell, in this folder.

| Step | Command |
|---|---|
| Compile, and make every asset and the map | `.\Scripts\Setup.ps1` |
| Make only some of the assets again | `.\Scripts\Bake.ps1 -Steps "sounds map"` |
| Package a standalone game | `.\Scripts\Package.ps1` |

The steps of the bake are tables, looks, textures, materials, kit, figures, people, sky, land, far, sounds, map and rebuild-map. Say `fresh-tables` instead of `tables` when numbers, moves or encounters have changed, and add `rebuild-map` when something in the world has moved.

`Content/Afterbell/Baked` and the map are made by these steps and are not in the repository.

## Look at it without playing

| Script | What it does |
|---|---|
| `Scripts\Look.ps1 -Views <file>` | Takes pictures from the places listed in `Scripts\Views` |
| `Scripts\Sheet.ps1` | Puts the last pictures on one sheet |
| `Scripts\Drive.ps1 -Do "wait 13; key Enter; hold W 2; click; shot name"` | Starts the packaged game, plays it with real keys and takes pictures |

## Tests without Unreal

The rules of the game are plain C++20 and are tested on their own:

```
cmake -S Tools/Offline -B Build/Offline -G Ninja
cmake --build Build/Offline
ctest --test-dir Build/Offline --parallel 4
```

The sounds have their own guide: [Sounds.md](Sounds.md).
