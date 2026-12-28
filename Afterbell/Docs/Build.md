# Build the game on Windows

## What you need

- Windows 11, or Windows 10 64-bit
- **Unreal Engine 5.8** from the Epic Games Launcher. The code is written to work from 5.6 on, but the project file names 5.8.
- **Visual Studio 2022** (17.14 or later) or **Visual Studio 2026**, with the workload *Game development with C++*. Unreal wants a certain MSVC toolset, and people report that Unreal 5.8 does not compile with toolset 14.51 or newer. `Setup.ps1` reads the right version from your engine and tells you if it is missing.
- Plenty of free disk space. The engine and Visual Studio alone take tens of gigabytes.
- A DirectX 12 graphics card
- Optional: CMake, for the tests that run without Unreal
- For browser play only: Git, and an NVIDIA, AMD or Intel graphics card that can encode video

Unreal's *Pixel Streaming 2* plugin comes with the engine. The project turns it on, along with Enhanced Input, Motion Warping, Procedural Mesh Component, Niagara, Python Script Plugin and Editor Scripting Utilities.

Put the project in a folder with a short path and no spaces, such as `C:\Games\Afterbell`. Epic's build and streaming scripts are happiest there.

## Steps

Run these from PowerShell in the `Afterbell` folder. `Set-ExecutionPolicy -Scope Process Bypass` allows the scripts for that window only.

| Step | Command | Result |
|---|---|---|
| 1. Compile and make the assets | `.\Scripts\Setup.ps1` | The map and everything in it |
| 2. Test | `.\Scripts\Test.ps1` | Number of tests passed and failed |
| 3. Package for testing | `.\Scripts\Package.ps1` | `Packaged\Development\Windows\Afterbell.exe` |
| 4. Package for players | `.\Scripts\Package.ps1 -Configuration Shipping` | `Packaged\Shipping\Windows\Afterbell.exe` |

Give players the whole `Windows` folder. The program needs the files beside it. If Windows says a runtime is missing, run the installer in `Windows\Engine\Extras\Redist\en-us` once.

The scripts find Unreal by themselves. If you have several versions, or a source build, name the folder: `.\Scripts\Setup.ps1 -EngineRoot "D:\UE_5.8"`. Each step adds the exact engine version, compiler and plugins to `Saved\BuildRecord.txt`.

## What Setup.ps1 does

1. Compiles the editor (`AfterbellEditor Win64 Development`).
2. Starts the Unreal editor and runs `Content/Python/afterbell_setup.py`. An editor window may open and seem to hang. Leave it alone, it closes by itself. That script
   - reads the 600 skills and 738 links from `Content/Afterbell/Data/Afterbell-Skills.json`
   - makes one data asset for each weapon, attack, boss and foe
   - imports the textures and builds the materials
   - bakes the models, characters, land, water and sounds
   - builds the World Partition map with its Data Layers.
3. Builds the simple stand-ins (HLODs) that show distant towers.

You can run it again at any time. It keeps data assets that already exist, so your changes to numbers stay. `-RebuildMap` places the world's squares again and leaves actors that you added alone.

To do the asset step inside the editor, open **Tools > Execute Python Script** and choose `afterbell_setup.py`.

## If something fails

| What you see | What to do |
|---|---|
| *Unreal Engine 5.6 or newer was not found* | Pass `-EngineRoot` with your engine folder |
| *No C++ compiler was found* | Open the Visual Studio Installer and add *Game development with C++* |
| *Unreal ... was made with MSVC toolset ...* | In the Visual Studio Installer, choose **Modify > Individual components** and add the MSVC build tools that the message names |
| Errors about `hash_map` in Unreal's own files | The same: the newest toolset no longer has it |
| The editor step fails to compile | Read the first line with `error`. The code has not been compiled in Unreal before, so expect to fix a few lines |
| *The asset step did not finish* | Search `Saved\Logs\Afterbell.log` for `Afterbell setup` |
| The map is empty | Run `.\Scripts\Setup.ps1 -RebuildMap` |

## Check the packaged game

Close Unreal and turn the network off, then:

1. Start `Afterbell.exe` and choose **New Game**.
2. Run a few minutes, rest at the shrine, open the pause menu and quit.
3. Start again, choose **Continue** and check that you stand where you left.
4. Change each graphics setting, and switch between full screen and a window.
5. Play with a gamepad from the title screen on.

## Commands behind the scripts

```bat
Engine\Build\BatchFiles\Build.bat AfterbellEditor Win64 Development -Project="<path>\Afterbell.uproject" -WaitMutex
Engine\Build\BatchFiles\RunUAT.bat BuildCookRun -project="<path>\Afterbell.uproject" -noP4 -platform=Win64 -target=Afterbell -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -prereqs -package -archive -archivedirectory="<path>\Packaged\Shipping"
```

The tests that need no Unreal also run on Linux and macOS:

```sh
cmake -S Tools/Offline -B Build/Offline -G Ninja
cmake --build Build/Offline
ctest --test-dir Build/Offline --parallel 4
```
