# CityWalk

A hyper-realistic third-person game made in Unreal Engine 5.8. You pick your outfit in the wardrobe, then walk, jog, sprint, crouch, slide and vault around with motion-matched animation that blends smoothly between every move.

![Wardrobe](docs/images/wardrobe.png)

## Download and play (Windows)

1. Go to **[Releases](https://github.com/ChocolateWafer1/CityWalk/releases/latest)** and download `CityWalk-Windows.zip`.
2. Right-click the zip, choose **Extract All…**, and extract it to a folder (it needs about 3 GB of free space).
3. Open the extracted folder and double-click **`CityWalk.exe`**.

If Windows shows "Windows protected your PC", click **More info**, then **Run anyway**. The game isn't code-signed.
If it says a file like `VCRUNTIME140.dll` is missing, run `Engine\Extras\Redist\en-us\vc_redist.x64.exe` from the same folder once, then start the game again.

**Needs:** Windows 10 or 11 (64-bit), a DirectX 12 graphics card (tested on a GTX 1060 6 GB laptop GPU), 16 GB RAM.

## Controls

| Key | Action |
|---|---|
| W A S D | Move |
| Mouse | Look around |
| Left Shift (hold) | Sprint |
| Left Ctrl | Toggle walk / jog |
| C | Crouch (sprint + C to slide) |
| Space | Jump, vault, mantle, climb |
| Middle mouse | Switch between free-look and strafing |
| Esc | Open the wardrobe (change clothes or quit) |

**In the wardrobe:** W / S pick a row, A / D change the item, drag or Q / E to turn the camera, mouse wheel to zoom, Enter to go.
Gamepads work too.

## What's in it

- **MetaHuman character** with real eyes, strand hair and a full body.
- **Wardrobe** with 9 tops, 6 bottoms, 5 pairs of shoes and 2 hats (or none). Clothes are simulated cloth fitted to the body, and skin under clothing is masked so nothing pokes through. Your outfit is saved between sessions.
- **Motion-matched locomotion** from Epic's Game Animation Sample: walk, jog, sprint, crouch, slide, jumps, vaults, hurdles and mantles all blend into each other.
- **Smooth third-person camera**, plus an orbiting wardrobe camera that frames each body part.

![Faces and hats](docs/images/faces-and-hats.jpg)
![Gameplay](docs/images/gameplay.jpg)

## Status

This is an early build. You play in Epic's sample test level for now. The city level and the photoreal daylight lighting setup are next.

## About this repository

This repo holds CityWalk's own code and tools:

- `Source/CityWalk`: the C++ game module. It covers the wardrobe UI and camera, outfit system (cloth garments, body masking, hat fitting), save game, a fix for the sample's slide sinking into the floor in packaged builds, and an offscreen test harness (`-CWScript=` / `-CWShots=`).
- `Config/CityWalk.DefaultGame.ini`: the outfit catalogue and packaging settings.
- `tools/`: Python (Unreal Editor and Blender) and PowerShell scripts that build the body materials and headless body mesh, fit the hats, import assets and package the game. Plus `tools/harness/` scripts for screenshot tests.

The art, animation and character content (Epic's Game Animation Sample, the MetaHuman and its clothing, and the hats) is **not** in this repo. Its licenses allow shipping it inside the game, but not re-uploading the raw files. To build from source you need:

1. Unreal Engine 5.8 and the free **Game Animation Sample** project from Fab.
2. The MetaHuman clothing packages listed in `CREDITS.md` and the two hats.
3. Copy `Source/` into the project, merge the `Config` files, add the CityWalk module to the `.uproject` (see the one in this repo), then run the scripts in `tools/` (they assume the project lives at `C:\CityWalk\GameAnimationSample`; edit the paths otherwise).

## Credits and license

See [CREDITS.md](CREDITS.md) and [EULA.txt](EULA.txt).

Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.
