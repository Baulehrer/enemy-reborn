# Enemy Reborn

*Enemy: Tempest of Violence* and *Enemy 2: Missing in Action* for the Amiga, in one program for Windows, macOS and
Linux. Start it, choose a game, play.

![Start menu](docs/screenshots/start-menu.png)

| | |
|---|---|
| ![Enemy 1](docs/screenshots/game-1.png) | ![Enemy 2](docs/screenshots/game-2.png) |
| ![The menu in the game](docs/screenshots/game-menu.png) | ![The intro](docs/screenshots/intro.png) |

## Features

- Both games in German and English, and the complete intro. Everything is included with the permission of the author.
- Start menu and a menu in the running game, with keyboard, mouse or gamepad.
- Five looks: Original, Retro, Retro Plus, Enhanced and Enhanced Plus, always at the full resolution of your screen.
- Original 4:3, whole pixels, or widescreen 16:9 without distortion.
- Save at any moment in six slots, and continue where you stopped.
- All levels can be chosen, one or two players, all keys and buttons can be changed.
- The games run unchanged on an emulated Amiga 1200 inside of the program. No Kickstart needed.

## Download

All packages are on the [releases page](../../releases).

| System | Package |
|---|---|
| Windows 10 or newer | `setup.exe` (installer) or `portable.zip` |
| Linux | `AppImage`: make it executable and start it, or `tar.xz` |
| macOS 11 or newer | `macos.zip` (preview, not signed: open it the first time with a right click → Open) |

## Your disks

The games are included. If you want to play your own disks (version 2.0, as ADF files), click **Disks** in the start
menu or drop the files on the window. The program recognises game, language and side. Your files are never changed.

## Controls

| | Keyboard | Gamepad |
|---|---|---|
| Move, climb, duck | Arrow keys or W A S D | D-pad or left stick |
| Fire, action | Space | A, B or X |
| Pause | P | LB |
| Replay | R | Back |
| Back to the last marker | Backspace | L3 |
| Show the open orders | Delete | Y |
| Help of the game | H | RB |
| Back to the title | Home | R3 |
| Menu | Esc | Start |
| Next look, fullscreen | F10, F11 | |

Everything can be changed in the menu under **Controls**. The German manual is linked on the info page of the start menu.

## Build it yourself

You need CMake 3.20 and GCC or Clang (on Windows with MSYS2).

```sh
cmake -B build
cmake --build build --parallel
build/enemy-reborn
```

More in [docs/BUILDING.md](docs/BUILDING.md).

## Licence

The program is free software under the [GPL 2](LICENSE), as it contains the emulator UAE. The games belong to André
Wüthrich, Anachronia. All parts are listed in [LICENSES.md](LICENSES.md).

Many thanks to André Wüthrich for Enemy, and to everybody who works on UAE and AROS.

## More Reborn ports

[Pinkie Reborn](https://github.com/Baulehrer/pinkie-reborn) ·
[Slamtilt Reborn](https://github.com/Baulehrer/slamtilt-reborn) ·
[Reborn Kit](https://github.com/Baulehrer/reborn-kit)
