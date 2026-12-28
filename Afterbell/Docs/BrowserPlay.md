# Play in a browser

A Windows PC runs the game and sends the picture to a browser. The game itself does not run in the browser, and the game on your PC never needs any of this.

## What you need

- A packaged game: `.\Scripts\Package.ps1 -Configuration Shipping`
- A graphics card that can encode video (NVIDIA NVENC, AMD AMF or Intel)
- Git, once, to download Epic's player page

## Start

```powershell
.\Scripts\StartBrowserPlay.ps1
```

The first start downloads and builds Epic's player page, which takes a few minutes. The script picks the branch that matches your engine, for example `UE5.8`. At the end it prints one link. Open it on the same PC, then click the picture to take control.

To play from another computer in your home, run:

```powershell
.\Scripts\StartBrowserPlay.ps1 -Share
```

Allow Node.js on private networks if Windows asks.

| Option | Meaning |
|---|---|
| `-Session anna` | Keeps Anna's saves apart from everybody else's. Use the same name to continue |
| `-Width 1280 -Height 720` | A smaller picture for a slow network |
| `-Port 8090` | Another port, if 8080 is taken |
| `-Configuration Development` | Runs the test build |

## Stop and restart

```powershell
.\Scripts\StopBrowserPlay.ps1
```

This stops only the two programs that the start script opened. Save in the game first with **Pause > Save now**. To restart, stop and then start again. Every start makes a new link, and old links stop working.

If the browser loses the connection, reload the page. The game keeps running and pauses by itself: after 8 seconds without input in a fight, or after a minute elsewhere.

## Controls in the browser

- Press **P** or click the button at the top right to pause. The browser keeps Esc, which only frees the mouse.
- Click the picture to give it the keyboard and mouse again.
- Browsers show a gamepad only after you press one of its buttons.
- If parries feel late, turn on **Pause > Options > Wider parry**. It adds 100 ms.

## Safety

- One player at a time. A second visitor is turned away.
- Nobody can connect without the secret code in the link.
- Do not forward the port to the internet. The link is not encrypted, and playing over the internet also needs a TURN server, which these scripts do not set up. Epic explains that in the `Docs` folder of its [player page project](https://github.com/EpicGames/PixelStreamingInfrastructure).

## If it does not work

| What you see | What to do |
|---|---|
| *The signalling server did not start* | Read `Saved\Logs\Signalling.log` |
| The page opens but stays black | Wait until the game has loaded. Then check that the graphics driver is current |
| *Port 8080 is in use* | Add `-Port 8090` |
| *The folder PixelStreamingInfrastructure holds ...* | You changed engine versions. Delete that folder and start again |
