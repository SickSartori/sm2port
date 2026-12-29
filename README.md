<div align="center">

<img src="docs/logo.png" alt="sm2port logo" width="150">

# sm2port · Spider-Man 2 PC Port

**An unofficial native Windows port of Spider-Man 2 for the original Xbox** (the Italian, the European
French/German/Spanish and the World releases).<br>
16:9 widescreen, up to 60 fps, a higher internal resolution, keyboard and mouse and optional modern effects, running
from your own disc image.

<a href="https://recomplauncher.com/game/sm2port"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

<a href="https://ko-fi.com/sicksartori"><img alt="Support me on Ko-fi" src="https://ko-fi.com/img/githubbutton_sm.svg" height="36"></a>

[![Latest release](https://img.shields.io/github/v/release/SickSartori/sm2port?label=release)](https://github.com/SickSartori/sm2port/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/SickSartori/sm2port/total)](https://github.com/SickSartori/sm2port/releases)
[![Platform](https://img.shields.io/badge/platform-Windows-blue)](#requirements)
[![Licence](https://img.shields.io/github/license/SickSartori/sm2port)](LICENSE)

[Download](https://github.com/SickSartori/sm2port/releases/latest) ·
[How to play](#how-to-play) ·
[Install](#installing) ·
[Controls](#controls) ·
[Settings](#settings) ·
[Known issues](#known-issues) ·
[Troubleshooting](#troubleshooting) ·
[Changelog](CHANGELOG.md) ·
[Support the project](#supporting-the-project)

</div>

> [!IMPORTANT]
> sm2port is an unofficial, non-commercial fan project. It is not affiliated with, endorsed by or sponsored by Marvel,
> Activision, Treyarch or Microsoft. Spider-Man is a trademark of Marvel.
>
> **No game data is included or distributed**: no disc images, no executables, no textures, sounds, music or films.
> To play you need your own, legally obtained copy of the game. sm2port reads everything it needs from your disc
> image while it runs. Please do not ask for game files or disc images, and do not share them.

> [!NOTE]
> **sm2port is in early development.** The game can be played from the title screen to the missions, but it has been
> tested for minutes, not hours, and may still have problems (see [Known issues](#known-issues)). If you find one,
> please [open an issue on GitHub](https://github.com/SickSartori/sm2port/issues).

## How to play

1. You need a disc image (`.iso` or `.cci`) of your own copy of **Spider-Man 2 for the Xbox**, the Italian, the
   European (French, German, Spanish) or the World release ([which ones work](#requirements)). It can stay wherever it
   is: nothing is copied.
2. Get sm2port from [RecompLauncher](https://recomplauncher.com/game/sm2port), or download the installer or the
   portable zip from the [latest release](https://github.com/SickSartori/sm2port/releases/latest)
   ([Installing](#installing)).
3. Start it and choose your disc image (in RecompLauncher, on the game's page): sm2port checks it and remembers it.
   Press **PLAY**.

## What it is

sm2port is a port, not a remaster. It runs the original 2004 game, with its own city, missions and soundtrack. The game's
x86 code runs natively on your PC; sm2port replaces the Xbox around it: its kernel, the NV2A graphics chip (on
Direct3D 11), the sound chip (on XAudio2) and the controllers (on SDL3, keyboard and mouse).

Compared with the console:

- **True 16:9**: the view keeps the height of 4:3 and widens to the sides, with no black bars. The full picture of the
  PAL game is shown (576 lines).
- **30 fps like the Xbox, or 60 fps** (in the launcher's settings; 60 needs a PC that handles twice the work).
- **Higher internal resolution** (up to 4K, or as many lines as your screen) with anisotropic filtering.
- **Modern effects**, all optional: light glow, sharpening, colour and vignette (F10 switches them on
  and off to compare).
- **The game's motion blur can be switched off**, if you prefer a still picture in fast moves and attacks.
- **The hero's look**: Spider-Man, Peter Parker, Spider-Man unmasked, or skins of your own.
- **Keyboard and mouse**, with the mouse moving the camera, and Xbox controllers for the first player.
- **A launcher** that checks your disc and holds the settings, and an **in-game menu** (F1, or Back+Start on a
  controller) that pauses the game.

## Requirements

- **Windows 10 or 11, 64-bit.** Nothing else to install: Direct3D 11, XAudio2 and the shader compiler are part of
  Windows. Windows **N** editions: install the Media Feature Pack, or `sm2runtime.dll` will not load.
- **A graphics card and driver with Direct3D 11** (feature level 11_0). One fast processor core matters more than a
  powerful graphics card.
- **A disc image** (`.iso` or `.cci`) of **Spider-Man 2 for the Xbox** in one of these releases:

  | Release | SHA-256 of `default.xbe` |
  |---|---|
  | Italy | `2c0032e3b579c2c4b51bd1740b46e37e9a5c77ab9e5788e1d4667e15ed4c2597` |
  | Europe (French, German, Spanish) | `0c466591001257abee3d96fc8844635b045cb037d66b0925ccb1a8c6d1b866fb` |
  | World | `e8353bf6d975b281a77c5f41f49bb9a05e9e82db93bfa8ba73af0c424a4313af` |

  XISO and full Redump dumps both work, in one file or split in parts, and so does the compressed CCI format. Other
  releases are not supported: sm2port checks the executable and tells you if the disc is a different version.

## Installing

**Installer**: download `sm2port-<version>-windows-setup.exe` from the
[releases page](https://github.com/SickSartori/sm2port/releases) and run it. It installs for your user only (no
administrator rights) and adds Start menu and desktop shortcuts. When a new version is out, the launcher says so: its
Update button downloads and checks the new installer, and you press Install.

**Portable**: download `sm2port-<version>-windows-portable.zip`, extract it where you like and start `sm2.exe`. The
files are code signed from 0.2.0 (see [Code signing policy](#code-signing-policy)); the certificate is new, so Windows
SmartScreen may still ask once whether you trust them ("More info", then "Run anyway").
To check a download, compare its SHA-256 with the `SHA256SUMS` file of the release.

Your settings (`sm2port.ini`), saves (`xbox_hdd`), logs (`logs`) and shader cache live in your `Documents\sm2port` folder
(`C:\Users\<you>\Documents\sm2port`), so updates and uninstalling never touch them and they are easy to find and copy. If you
played an earlier version (0.1.1 or before), your files are in `%LOCALAPPDATA%\sm2port` and stay in use there until you
move them: the launcher offers to, and moving never overwrites anything. To keep everything next to `sm2.exe` instead
(a USB stick, say), create an empty file named `portable.txt` there. Started by RecompLauncher, the game always keeps
them next to `sm2.exe`.

If your saves are in one of these folders and the game now uses another (you moved from the installer to RecompLauncher,
say), it tells you before starting and offers to copy them: the saves already in use go to `saves_backup`, nothing is
deleted, and the question comes only once (delete `other_saves.txt` to be asked again).

Settings, Game in the launcher backs up your saves and restores a backup. Each backup is a numbered folder in
`saves_backup`; the saves a restore replaces become a new backup, so you can always go back. They are on the same disk
as the game's files: copy `saves_backup` elsewhere to be safe from a broken disk.

### Linux (experimental)

sm2port is a Windows program; like [mc3port](https://github.com/SickSartori/mc3port#linux-experimental), which uses the
same runtime, it runs on Linux through **Proton** or **Wine**. **Use Proton if you can.** We have only tried a few minutes
of it on Arch Linux, with no graphics card and no sound: with GE-Proton 11-20 the city and the HUD were drawn right, and one
start of eight closed by itself; with Wine 11.23 and no 32-bit libraries the game stayed at its loading screen. Please
[tell us how it goes](https://github.com/SickSartori/sm2port/issues) on your PC, with `sm2port.log`.

- **A recent Wine with 32-bit support** (sm2port is a 32-bit program), with the 32-bit Vulkan and OpenGL libraries of
  your distribution: without them Wine has no Direct3D 11.
- **The Linux package**, `sm2port-<version>-linux-wine.tar.gz`: extract it and run `sh sm2port/install.sh`. It copies
  sm2port to `~/.local/share/sm2port`, makes a Wine prefix of its own there, checks that Direct3D 11 starts (and says
  what to install if it does not), and adds the `sm2port` command and an applications menu entry. Run it again to
  update. Settings and saves are in that one folder; the script says how to remove it.
- **Or the portable zip**: extract it and run its `sm2.exe` with Proton, or `wine sm2.exe` from its folder.
- **Keep `d3dcompiler_47_microsoft.dll` next to `sm2.exe`**: it is Microsoft's shader compiler, which sm2port uses
  under Wine because Wine's own makes some shaders wrong (found in mc3port, issue 49).

## First start

The launcher opens and asks for your disc image. Choose the `.iso` (or `.cci`) file: sm2port checks it and remembers
where it is. Then pick a quality preset and the frame rate and press **PLAY**.

## Controls

A controller is recommended. Xbox controllers (360, One and Series) work as on the console. PlayStation, Switch and most
other USB or Bluetooth pads work too, through SDL3, with the buttons in the Xbox positions (the bottom face button is A);
their buttons can be moved around in the launcher's **Controls** page (Controller tab). The keyboard is controller 1
too, with or without a controller, and so is the mouse without one; every key can be changed on the same page (Keyboard tab).

| Input | Xbox controller |
|---|---|
| W / A / S / D | left stick (move) |
| Mouse, or the arrow keys | right stick (camera) |
| Space | A (jump) |
| Left mouse button | X (attack) |
| Right mouse button | right trigger (web swing) |
| Left Shift | left trigger (sprint) |
| Left Ctrl | B (dodge, cling to walls) |
| F | Y (web attack) |
| Q | B+Y (grab, pick up) |
| E | left and right trigger (web zip, once bought) |
| R | Black (Spider Reflexes, slow motion) |
| Middle mouse button | White (recenter the camera) |
| Tab | D-pad down (lock the camera on) |
| Esc / M | Start (pause) / Back (map) |
| I / J / L | D-pad up, left, right |
| C / V | left / right stick click |

| PC key | Action |
|---|---|
| F1 (controller: Back+Start) | in-game menu: settings, controls, resume, exit; the game pauses meanwhile |
| F11 or Alt+Enter | full screen (without a border, so Alt+Tab is instant) on and off; the mode is kept for the next start |
| F10 | modern effects on and off |
| F7 | HUD hidden and shown again (for photos and videos) |

The mouse moves the camera while the game window is in front and the game runs (the cursor hides after a few seconds
without moving). Settings
`mouse_look` and `mouse_sensitivity` in `sm2port.ini` turn it off or change its speed. After 3 seconds without moving the
mouse the game's camera goes back behind Spider-Man by itself: Controls, Mouse in the launcher and in the in-game menu
make that at once or never (`mouse_camera_hold`).

## Settings

Everything is in the launcher's **Settings** page, in the in-game menu (F1) and in `sm2port.ini` (each key is explained
there). Language, frame rate, VSync, aspect ratio and resolution apply the next time the game starts.

| Setting | What it does |
|---|---|
| Game language | the game's own languages for your release, by default like Windows |
| Frames per second | 30 like the Xbox, 60, or 120 for a fast processor and a screen of 120 Hz or more (the game keeps its speed; where the PC cannot keep up, fewer frames are shown) |
| VSync | off by default: frames are shown at once, and the picture can tear (a horizontal line where two frames meet) in fast camera moves. On: it never tears, but a PC that cannot keep up may skip frames |
| Aspect ratio | 16:9 (as high as 4:3 and wider to the sides; `wide_view = 0` in `sm2port.ini` for the Xbox's, as wide as 4:3 with less above and below), 4:3, or 21:9: your screen's own shape when it is wider than 16:9 (21:9, 32:9), with the view widened to the sides; films and loading screens stay 16:9, with bars at the sides |
| Hero | Spider-Man, Peter Parker or Spider-Man unmasked; only the look changes. A skin of your own is a folder of repainted textures: "Skins folder...", in the launcher, opens the place for it with a template and its instructions |
| Time of day | the game's own clock, or always dawn, day, sunset or night |
| Round HUD in 16:9 | the health ring keeps its shape in 16:9 instead of stretching |
| Sharp textures | off by default: the textures of streets, buildings and people enlarged two times with their edges kept, sharper from close; they take more graphics memory and sharpen a few seconds after a place loads |
| Draw distance | how far away cars, pedestrians and full-detail buildings are drawn: 100% (the default) like the Xbox, up to 300%. Traffic and pedestrians also appear further away. More work for the processor and the graphics card: in tests at 60 fps, 200% cost about a tenth of the frames, 300% about a quarter. Applies at the next start |
| Field of view | 75% to 130% of the game's own |
| Quality | Original (like the Xbox), Balanced or High: filtering and effects together |
| Internal resolution | Auto (as many lines as your screen), or from SD 480p up to 4K |
| Modern effects | glow, sharpening, colour, vignette |
| Gamma and brightness | the 3D scene's, with the modern effects on or off (the HUD, menus and films stay as they are): gamma 0.8 to 1.4 (1, the default, is the game's), brightness 80 to 120% (more lifts the dark parts) |
| Pause in the background | opens the in-game menu (and pauses) when you switch to another window |
| Controller rumble | how strongly the controllers rumble, 0 to 100% of what the game asks (100%, the default); 0 turns it off |

## Known issues

- **Textures**: some textures look wrong in places (blurred or stretched surfaces, odd stripes on some buildings).
- **Sound**: the game's sounds, music and films play, but the Xbox sound chip's own effects are left out and a sound's
  place in the street becomes a level in each ear, not the console's filters. The sound may differ from the console.
- Online play (Xbox Live) is not available. Only the Italian, the European (French, German, Spanish) and the World releases are supported.
- On screens wider than 16:9, choose 21:9 in the settings: the game's menus and texts, and the web counter at the bottom left, are then wider than they should be, and films and loading screens keep bars at the sides.
- Linux (Proton, Wine) is experimental and little tried: see [Linux](#linux-experimental).

## Troubleshooting

- **"Cannot load sm2runtime.dll"**: the file must be next to `sm2.exe`. On Windows N editions install the Media Feature
  Pack; an antivirus may also have quarantined the file (the SHA-256 in `SHA256SUMS` lets you check it).
- **The program closes at once, or the game crashes**: open the launcher's **About** page and press **Log folder**;
  `sm2port.log` says what happened last.
- **The game is not smooth**: choose 30 fps, a lower internal resolution, or the **Balanced** or **Original** preset.
- **The disc is refused**: only the releases in the table above are supported; the launcher's message says what it found.

To report a problem, press **Report a problem** on the launcher's **About** page: it opens the form on GitHub with your
version and PC filled in, and the folder with `sm2port.log` to attach.

## Building from source

sm2port's game-specific code is here; the shared runtime it builds on (the Xbox kernel, memory and threads, the
graphics chip's registers and textures, disc reading) is an open-source library shared with
[mc3port](https://github.com/SickSartori/mc3port): [xport](https://github.com/SickSartori/xport), a git
submodule in `external/xport`.

You need Visual Studio with "Desktop development with C++" (MSVC x86 tools, Windows SDK, CMake
tools), `git submodule update --init`, then from a Developer PowerShell in the project folder:

```
cmake -S . -B build/pc-x86 -A Win32
cmake --build build/pc-x86 --config Release
```

`tools/package.ps1` (PowerShell 7) builds the release zip and its `SHA256SUMS` in `dist/`. Technical notes, test switches
and debugging tools are in [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) (in Italian).

## How this was made

sm2port was written with heavy use of AI (Anthropic's Claude), directed and tested by the author on real hardware.
xemu and other open-source Xbox projects were studied as references only; no code was copied from them.

## Credits

- [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut, MIT licence: the launcher's interface.
- [Barlow](https://github.com/jpt/barlow) by Jeremy Tribby, SIL Open Font License: the launcher's font.
- The launcher's background music and its background pictures were generated for the project with ElevenLabs Music and
  Magnific, and are under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The program icon and logo were drawn
  for the project after the lettering of the game's title (`tools/make_logo.py`).

## Code signing policy

From 0.2.0 the Windows files (`sm2.exe`, `sm2runtime.dll`, the installer and its uninstaller) are code signed with a
Certum Open Source Code Signing certificate issued to the author: Windows shows the publisher
**Open Source Developer Gabriel Sartori**. Every file is built from this repository and
[xport](https://github.com/SickSartori/xport) by GitHub Actions ([release workflow](.github/workflows/release.yml));
the author then signs those same files on their own PC (`tools/package.ps1 -From <the workflow's zip> -Sign`: the
key cannot leave Certum's service, so the workflow cannot sign) and uploads them to the release, which lists their
SHA-256 in `SHA256SUMS`. Earlier releases are not signed.

## Privacy

sm2port collects no personal data and has no telemetry. The only connection it makes on its own is the update check:
when the launcher opens, it asks `api.github.com` for this project's latest release. You can turn it off in the
installer, or at any time with `check_updates = 0` in `Documents\sm2port\sm2port.ini`; started from RecompLauncher, it
is always off. If you accept an update, an installed copy downloads the new installer and `SHA256SUMS` from this
project's GitHub releases, keeps the installer only if its SHA-256 is listed there and it is signed by the same
publisher as the copy you are running, and starts it when you press Install; if that cannot be done, your browser
downloads it. sm2port installs nothing without that press. **Report a problem** only opens GitHub's bug form in your browser, filled in for you to read and send
yourself.

## Supporting the project

[![Ko-fi](https://img.shields.io/badge/Ko--fi-buy_me_a_coffee-FF5E5B?style=for-the-badge&logo=kofi&logoColor=white)](https://ko-fi.com/sicksartori)

sm2port is free and always will be: no paid builds, no early access, no locked features. If you enjoy it and want to
say thanks, you can support its author on [Ko-fi](https://ko-fi.com/sicksartori). It is never needed to play, and it buys nothing: it gives more time for fixes,
features and the next port.

## Licence

sm2port's code in this repository is released under the [MIT licence](LICENSE), and so is the shared runtime
[xport](https://github.com/SickSartori/xport). Third-party parts keep their own licences, listed in
[THIRD_PARTY.md](THIRD_PARTY.md). The game itself, and everything read from your disc, belongs to its owners.
