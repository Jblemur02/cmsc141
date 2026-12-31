# Afterbell

An open-world parkour and sword-combat game for Windows, made with Unreal Engine 5. You can also play it in a browser, streamed from a Windows PC.

**Where it stands:** the game's rules, world, story, menus, models and sounds are written and pass their tests outside Unreal. The Unreal project is complete as source code, but nobody has compiled or opened it in Unreal yet. There is no packaged game to download. [Docs/Status.md](Docs/Status.md) lists what is done, what was tested and what is left.

## Play it on your Windows PC

1. Install the programs listed in [Docs/Build.md](Docs/Build.md#what-you-need).
2. Open PowerShell in this folder and run:

   ```powershell
   Set-ExecutionPolicy -Scope Process Bypass
   .\Scripts\Setup.ps1
   ```

   This compiles the project and makes its models, sounds, materials and map. The first run takes a long time.
3. Open `Afterbell.uproject` and press **Play**.

To get a standalone game, run `.\Scripts\Package.ps1`. To play in a browser, see [Docs/BrowserPlay.md](Docs/BrowserPlay.md).

## Controls

Every action can be changed under **Pause > Controls**.

| Action | Keyboard and mouse | Gamepad (Xbox names) |
|---|---|---|
| Move, look | WASD, mouse | Left stick, right stick |
| Sprint, wall run | Shift | L3 |
| Jump, climb, fly | Space | A |
| Slide, drop from a wall | Ctrl | B while sprinting or on a wall |
| Dodge, air dash | C | B |
| Roll | Left Alt, or dodge twice, or dodge while sprinting | B twice, or B while sprinting in a fight |
| Light, heavy attack | Left mouse, F | RB, RT |
| Guard, parry | Right mouse | LB |
| Spend a charge, awaken | E, Q | LT, LB + LT |
| Lock on, change target | Middle mouse, wheel | R3, flick the right stick |
| Swap weapon, sheathe | X, V | Y, LB + Y |
| Interact, heal | R, H | X, X with nothing in reach |
| Draw or put away the ranged weapon | Z | LB + L3 |
| Aim, loose, other shoulder | Right mouse, left mouse, F | LB, RB, R3 |
| Reload | R while aiming or with nothing in reach, N anywhere | X while aiming, or with nothing in reach once she is healed |
| Spirit arts | 1 to 4 | D-pad |
| Skill map, map, pause | K, M, Esc | Pause menu, View, Menu |

Dodge just before a blow or a shot lands for a perfect dodge: everybody else slows down for a moment and the next hit counts for half as much again. It also works against blows that cannot be blocked. A roll goes further and is safe for longer, but there is a short rest after it, and each further roll in a row is worse.

In a browser, P also pauses, because the browser keeps Esc for itself.

The skill map has two charts. Tab (left stick pressed) changes the chart, / (Y) searches, the wheel zooms. Learned skills can be refunded for free at a safe place.

## What is in this folder

| Folder | Contents |
|---|---|
| `Source/AfterbellRules` | The whole game without Unreal: movement, combat, skills, quests, land, menus, sound. Plain C++20 |
| `Source/Afterbell` | The Unreal side: character, camera, saves, streaming, drawing |
| `Source/AfterbellEditor` | Turns the rules' models, sounds and tables into Unreal assets |
| `Content` | The skill list, fonts, textures and the setup script. `Setup.ps1` makes the rest |
| `Scripts` | Setup, packaging, tests and browser play |
| `Tools/Offline` | Tests that run without Unreal |
| `Docs` | Build guide, browser play, design notes, status and credits |
