# Afterbell

An open-world parkour and sword-combat game for Windows, made with Unreal Engine 5. You can also play it in a browser, streamed from a Windows PC.

**Where it stands:** it compiles in Unreal Engine 5.8.4, builds its map, and has been packaged and played on Windows as a Development build. Work on it goes on: [Docs/Status.md](Docs/Status.md) lists what is done, what was tested and what is left. There is no download yet.

## Play it on your Windows PC

1. Install the programs listed in [Docs/Build.md](Docs/Build.md#what-you-need).
2. Open PowerShell in this folder and run:

   ```powershell
   Set-ExecutionPolicy -Scope Process Bypass
   .\Scripts\Setup.ps1
   .\Scripts\Package.ps1
   ```

   The first run takes a long time.
3. Start `Packaged\Development\Windows\Afterbell2.exe`.

You can also open `Afterbell2.uproject` and press **Play**.

## Controls

Every action can be changed under **Pause > Controls**.

| Action | Keyboard and mouse | Gamepad (Xbox names) |
|---|---|---|
| Move, look | WASD, mouse | Left stick, right stick |
| Sprint, wall run, gallop | Shift | L3 |
| Jump, climb, fly | Space | A |
| Crouch, slide, drop from a wall, brake | Ctrl | B at a sprint, LB + B |
| Dodge, air dash | C | B |
| Roll | Left Alt, or dodge twice, or dodge while sprinting | B twice, or B while sprinting in a fight |
| Light, heavy attack | Left mouse, F | RB, RT |
| Guard, parry | Right mouse | LB |
| Riposte | Light or heavy attack right after a parry | The same |
| Spend a charge, awaken | E, Q | LT, LB + LT |
| Element, choose one, second form | T, hold T, guard + T | LB + RT |
| Spirit arts | 1 to 4 | D-pad |
| Lock on, change target | Middle mouse, wheel | R3, flick the right stick |
| Swap weapon, sheathe | X, Y | Y, LB + Y |
| Takedown from behind, hold to spare | G | X at his back |
| Throw a stone | B | LB + R3 |
| Draw or put away the ranged weapon | Z | LB, then L3 |
| Aim, loose, other shoulder | Right mouse, left mouse, F | LB, RB, R3 |
| Reload | R while aiming, N anywhere | X while aiming |
| Mount, choose a mount | V, hold V | LB + X |
| Interact, heal | R, H | X, X with nothing in reach |
| Skill map, gear, map, journal, pause | K, I, M, J, Esc | Pause menu, View, Menu |

Dodge just before a blow or a shot lands for a perfect dodge: everybody else slows down for a moment and the next hit counts for half as much again. It also works against blows that cannot be blocked. A roll goes further and is safe for longer, but there is a short rest after it, and each further roll in a row is worse.

**Parry:** press guard as the blow lands. The foe's weapon flashes just before: pale means it can be parried, red means get out of the way. It works in the middle of your own swing too. A parry knocks a piece out of the foe's guard bar (bronze, under his health); if the bar did not move you were early and only blocked.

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
| `Tools/Sound` | Builds the sounds and the music, see [Docs/Sounds.md](Docs/Sounds.md) |
| `Docs` | The brief, build guide, weapons, sounds and status |
